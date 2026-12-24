// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2021 MediaTek Inc.
 *
 * Author: KY Liu <ky.liu@mediatek.com>
 */

#include <linux/kernel.h>
#include <linux/mod_devicetable.h>
#include <linux/mfd/core.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/regmap.h>
#include <linux/spmi.h>

static const struct mfd_cell mt6685_devs[] = {
	{
		.name = "mt6685-clkbuf",
		.of_compatible = "mediatek,mt6685-clkbuf",
	}, {
		.name = "mt6685-tb-clkbuf",
		.of_compatible = "mediatek,mt6685-tb-clkbuf",
	}, {
		.name = "mt6685-rtc",
		.of_compatible = "mediatek,mt6685-rtc",
	}, {
		.name = "mt6685-audclk",
		.of_compatible = "mediatek,mt6685-audclk",
	}, {
		.name = "mt6685-consys",
		.of_compatible = "mediatek,mt6685-consys",
	}, {
		.name = "mt6685-gps",
		.of_compatible = "mediatek,mt6685-gps",
	}, {
		.name = "mt6685-335clk",
		.of_compatible = "mediatek,mt6685-335clk",
	}
};

static const struct regmap_config spmi_regmap_config = {
	.reg_bits	= 16,
	.val_bits	= 8,
	.max_register	= 0x2000,
	.fast_io	= true,
	.use_single_read = true,
	.use_single_write = true
};

static int mt6685_add_children(struct spmi_device *sdev)
{
	struct mfd_cell *cells;
	int i, nr_cells = 0;

	cells = devm_kcalloc(&sdev->dev, ARRAY_SIZE(mt6685_devs),
			     sizeof(*cells), GFP_KERNEL);
	if (!cells)
		return -ENOMEM;

	for (i = 0; i < ARRAY_SIZE(mt6685_devs); i++) {
		struct device_node *np;

		cells[nr_cells] = mt6685_devs[i];
		np = of_get_compatible_child(sdev->dev.of_node,
					     cells[nr_cells].of_compatible);
		if (np) {
			of_node_put(np);
		} else {
			/*
			 * Optional child node is absent. Register the cell by
			 * name without asking mfd-core to locate a DT node, so
			 * name-matched drivers still work without warnings.
			 */
			cells[nr_cells].of_compatible = NULL;
		}
		nr_cells++;
	}

	return devm_mfd_add_devices(&sdev->dev, -1, cells, nr_cells,
				    NULL, 0, NULL);
}

static int mt6685_spmi_probe(struct spmi_device *sdev)
{
	int ret;
	struct regmap *regmap;

	regmap = devm_regmap_init_spmi_ext(sdev, &spmi_regmap_config);
	if (IS_ERR(regmap)) {
		pr_info("Failed to init mt6685 regmap: %ld\n", PTR_ERR(regmap));
		return PTR_ERR(regmap);
	}

	ret = mt6685_add_children(sdev);
	if (ret) {
		pr_info("Failed to add child devices: %d\n", ret);
		return ret;
	}

	return 0;
}

static const struct of_device_id mt6685_id_table[] = {
	{ .compatible = "mediatek,mt6685", },
	{ }
};
MODULE_DEVICE_TABLE(of, mt6685_id_table);

static struct spmi_driver mt6685_spmi_driver = {
	.probe = mt6685_spmi_probe,
	.driver = {
		.name = "mt6685",
		.of_match_table = mt6685_id_table,
	},
};
module_spmi_driver(mt6685_spmi_driver);

MODULE_DESCRIPTION("Mediatek SPMI MT6685 Clock IC driver");
MODULE_AUTHOR("KY Liu <ky.liu@mediatek.com>");
MODULE_LICENSE("GPL v2");
