// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2014 The Chromium OS Authors.
 */

#include "can.h"
#include "printf.h"

int dm_can_setrate(struct udevice *dev, struct can_rate_info configs)
{
	struct dm_can_ops *ops;
	struct dm_can_device *plat = dev->plat;

	ops = can_get_ops(dev);
	if (ops->can_setrate)
		return ops->can_setrate(plat, configs);

	return -1;
}

int dm_can_setfilter(struct udevice *dev, struct can_filter_info configs)
{
	struct dm_can_ops *ops;
	struct dm_can_device *plat = dev->plat;

	ops = can_get_ops(dev);
	if (ops->can_setfilter)
		return ops->can_setfilter(plat, configs);

	return -1;
}

#ifndef PRODUCT_SBL_DL
void dm_can_recv_isr_cb_register(struct udevice *dev,can_rx_isr_cb_type pfucn)
{
	struct dm_can_ops *ops = can_get_ops(dev);
	if(pfucn != NULL_PTR)
	{
		ops->can_recv_isr_cb = pfucn;
	}

}
#endif

ssize_t dm_can_recv(struct udevice *dev, struct can_frame_info *buf, uint32_t len)
{
	struct dm_can_ops *ops;
	struct dm_can_device *plat = dev->plat;

	if (len == 0) {
		printf("%s len is zero!\n", __func__);
		return -1;
	}

	ops = can_get_ops(dev);
	if (ops->can_recv)
		return ops->can_recv(plat, buf, len);

	return -1;
}

int dm_can_xfer(struct udevice *dev, const struct can_frame_info *frame)
{
	struct dm_can_ops *ops;
	struct dm_can_device *plat = dev->plat;

	ops = can_get_ops(dev);
	if (ops->can_xfer)
		return ops->can_xfer(plat, frame);

	return -1;
}

int dm_can_init(struct udevice *dev)
{
	struct dm_can_ops *ops;
	struct dm_can_device *plat = dev->plat;

	ops = can_get_ops(dev);
	if (ops->can_init)
		return ops->can_init(plat);

	return -1;
}

#ifndef PRODUCT_SBL_DL
void dm_can_uclassregister(struct udevice *udev,unsigned long Can_Base)
{
	dm_can_deviceregister_canbase(udev,Can_Base);
}
#else
void dm_can_uclassregister(struct udevice *udev)
{
	dm_can_deviceregister(udev);
}
#endif