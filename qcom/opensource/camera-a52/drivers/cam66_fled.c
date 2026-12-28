// SPDX-License-Identifier: GPL-2.0-only
/*
 * Flash LED of the SM5714 charger chip on Samsung phones.
 *
 * The LED is fed by the boost converter of the charger. The charger driver of
 * this kernel leaves the registers used here alone, so this driver talks to
 * the chip on its own.
 */
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/mfd/sm/sm5714/sm5714.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/platform_device.h>

#define CHG_STATUS1		0x0d
#define   ST1_VBUSPOK		BIT(0)
#define CHG_CNTL2		0x14
#define   CNTL2_MODE		GENMASK(3, 0)
#define   MODE_CHARGE		5
#define   MODE_OTG		7
#define   MODE_FLASH_BOOST	8
#define CHG_BSTCNTL1		0x23	/* voltage and current limit of the boost */
#define   BST_CHARGE		0x01	/* 4.5 V, 500 mA */
#define   BST_FLASH		0x06	/* 5.1 V, 500 mA */
#define   BST_OTG		0x46	/* 5.1 V, 900 mA */
#define   BST_MASK		0xcf
#define CHG_FLEDCNTL1		0x41
#define   FLED_MODE		GENMASK(1, 0)
#define   FLED_OFF		0
#define   FLED_PINS		3	/* the pins switch the LED */
#define CHG_FLEDCNTL2		0x42	/* flash in bits 0-3, torch in bits 4-6 */

enum { LED_NONE, LED_TORCH, LED_FLASH };

struct cam66_fled {
	struct device *dev;
	struct i2c_client *chip;
	struct gpio_desc *flash_en, *torch_en;
	struct mutex lock;
	u32 flash_level, preflash_level, torch_level, factory_level;
	int on;			/* LED_* */
	unsigned int sysfs_value;
};

static struct cam66_fled *cam66_fled;

static int fled_read(struct cam66_fled *f, u8 reg)
{
	return i2c_smbus_read_byte_data(f->chip, reg);
}

static void fled_update(struct cam66_fled *f, u8 reg, u8 mask, u8 val)
{
	int old = fled_read(f, reg);

	if (old >= 0 && (old & mask) != val)
		i2c_smbus_write_byte_data(f->chip, reg, (old & ~mask) | val);
}

static void fled_power(struct cam66_fled *f, int led)
{
	int mode = fled_read(f, CHG_CNTL2), st = fled_read(f, CHG_STATUS1);
	bool vbus = st > 0 && (st & ST1_VBUSPOK);

	/* a USB stick is being fed: the boost converter is on already */
	if (mode < 0 || (mode & CNTL2_MODE) == MODE_OTG)
		return;

	if (led == LED_NONE || (led == LED_TORCH && vbus)) {
		fled_update(f, CHG_CNTL2, CNTL2_MODE, MODE_CHARGE);
		fled_update(f, CHG_BSTCNTL1, BST_MASK, BST_CHARGE);
		return;
	}

	fled_update(f, CHG_BSTCNTL1, BST_MASK, led == LED_FLASH ? BST_FLASH : BST_OTG);
	if (!vbus && (mode & CNTL2_MODE) != MODE_FLASH_BOOST) {
		/* the converter has to run before it feeds the LED */
		fled_update(f, CHG_CNTL2, CNTL2_MODE, MODE_OTG);
		usleep_range(2000, 2200);
	}
	fled_update(f, CHG_CNTL2, CNTL2_MODE, MODE_FLASH_BOOST);
	usleep_range(2000, 2200);
}

static void fled_set(struct cam66_fled *f, int led, u8 level)
{
	if (led == LED_NONE) {
		gpiod_set_value_cansleep(f->torch_en, 0);
		gpiod_set_value_cansleep(f->flash_en, 0);
		fled_update(f, CHG_FLEDCNTL1, FLED_MODE, FLED_OFF);
		if (f->on != LED_NONE)
			fled_power(f, LED_NONE);
		f->on = LED_NONE;
		return;
	}

	if (led == LED_FLASH)
		fled_update(f, CHG_FLEDCNTL2, 0x0f, min_t(u8, level, 0x0f));
	else
		fled_update(f, CHG_FLEDCNTL2, 0x70, min_t(u8, level, 7) << 4);

	if (f->on != led)
		fled_power(f, led);
	fled_update(f, CHG_FLEDCNTL1, FLED_MODE, FLED_PINS);
	gpiod_set_value_cansleep(f->torch_en, led == LED_TORCH);
	gpiod_set_value_cansleep(f->flash_en, led == LED_FLASH);
	f->on = led;
}

/* called by the camera drivers, with a current in mA or 0 for the usual one */
int32_t sm5714_fled_mode_ctrl(int state, uint32_t ma)
{
	struct cam66_fled *f = cam66_fled;
	u8 torch = 0, flash = 0;

	if (!f)
		return -ENODEV;

	if (ma >= 50)
		torch = min_t(u32, (ma - 50) / 25, 7);
	if (ma >= 900)
		flash = min_t(u32, 3 + (ma - 900) / 50, 0x0f);
	else if (ma >= 700)
		flash = (ma - 600) / 100;

	mutex_lock(&f->lock);
	switch (state) {
	case SM5714_FLED_MODE_MAIN_FLASH:
		fled_set(f, LED_FLASH, ma ? flash : f->flash_level);
		break;
	case SM5714_FLED_MODE_TORCH_FLASH:
		fled_set(f, LED_TORCH, ma ? torch : f->torch_level);
		break;
	case SM5714_FLED_MODE_PRE_FLASH:
		fled_set(f, LED_TORCH, ma ? torch : f->preflash_level);
		break;
	case SM5714_FLED_MODE_PREPARE_FLASH:
		break;
	default:
		fled_set(f, LED_NONE, 0);
	}
	mutex_unlock(&f->lock);

	return 0;
}

static ssize_t rear_flash_store(struct device *dev, struct device_attribute *attr,
				const char *buf, size_t count)
{
	struct cam66_fled *f = cam66_fled;
	unsigned int val;

	if (!f)
		return -ENODEV;
	if (kstrtouint(buf, 10, &val))
		return -EINVAL;
	if (val > 1 && val != 100 && val != 200 && (val < 1001 || val > 1010))
		return -EINVAL;

	mutex_lock(&f->lock);
	f->sysfs_value = val;
	if (!val)
		fled_set(f, LED_NONE, 0);
	else if (val == 200)
		fled_set(f, LED_FLASH, f->factory_level);
	else if (val == 100)
		fled_set(f, LED_TORCH, 7);
	else if (val == 1)
		fled_set(f, LED_TORCH, 1);
	else
		fled_set(f, LED_TORCH, val - 1001);
	mutex_unlock(&f->lock);

	return count;
}

static ssize_t rear_flash_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%u\n", cam66_fled ? cam66_fled->sysfs_value : 0);
}

/* /sys/class/camera/flash/rear_flash, made by cam_sysfs_init.c */
struct device_attribute cam66_rear_flash =
	__ATTR(rear_flash, 0664, rear_flash_show, rear_flash_store);

static int cam66_fled_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct device_node *np;
	struct cam66_fled *f;

	f = devm_kzalloc(dev, sizeof(*f), GFP_KERNEL);
	if (!f)
		return -ENOMEM;
	f->dev = dev;
	mutex_init(&f->lock);

	np = of_parse_phandle(dev->of_node, "charger", 0);
	if (!np)
		np = of_find_compatible_node(NULL, NULL, "siliconmitus,sm5714");
	if (!np)
		return dev_err_probe(dev, -EINVAL, "no charger\n");
	f->chip = of_find_i2c_device_by_node(np);
	of_node_put(np);
	if (!f->chip)
		return -EPROBE_DEFER;

	f->flash_en = devm_gpiod_get(dev, "flash-en", GPIOD_OUT_LOW);
	f->torch_en = devm_gpiod_get(dev, "torch-en", GPIOD_OUT_LOW);
	if (IS_ERR(f->flash_en) || IS_ERR(f->torch_en)) {
		put_device(&f->chip->dev);
		return dev_err_probe(dev, IS_ERR(f->flash_en) ? PTR_ERR(f->flash_en) :
				     PTR_ERR(f->torch_en), "no pins\n");
	}

	f->flash_level = 0x0f;
	f->preflash_level = 7;
	f->torch_level = 7;
	of_property_read_u32(dev->of_node, "flash-brightness", &f->flash_level);
	of_property_read_u32(dev->of_node, "preflash-brightness", &f->preflash_level);
	of_property_read_u32(dev->of_node, "torch-brightness", &f->torch_level);
	of_property_read_u32(dev->of_node, "factory_current", &f->factory_level);

	platform_set_drvdata(pdev, f);
	fled_set(f, LED_NONE, 0);
	cam66_fled = f;

	return 0;
}

static int cam66_fled_remove(struct platform_device *pdev)
{
	struct cam66_fled *f = platform_get_drvdata(pdev);

	cam66_fled = NULL;
	mutex_lock(&f->lock);
	fled_set(f, LED_NONE, 0);
	mutex_unlock(&f->lock);
	put_device(&f->chip->dev);
	return 0;
}

static void cam66_fled_shutdown(struct platform_device *pdev)
{
	cam66_fled_remove(pdev);
}

static const struct of_device_id cam66_fled_match[] = {
	{ .compatible = "siliconmitus,sm5714-fled" },
	{ }
};
MODULE_DEVICE_TABLE(of, cam66_fled_match);

static struct platform_driver cam66_fled_driver = {
	.probe = cam66_fled_probe,
	.remove = cam66_fled_remove,
	.shutdown = cam66_fled_shutdown,
	.driver = {
		.name = "sm5714-fled",
		.of_match_table = cam66_fled_match,
	},
};

static int __init cam66_fled_init(void)
{
	return platform_driver_register(&cam66_fled_driver);
}

static void __exit cam66_fled_exit(void)
{
	platform_driver_unregister(&cam66_fled_driver);
}

module_init(cam66_fled_init);
module_exit(cam66_fled_exit);
