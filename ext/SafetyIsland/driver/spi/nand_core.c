// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2017 Free Electrons
 *
 * Authors:
 *	Boris Brezillon <boris.brezillon@free-electrons.com>
 *	Peter Pan <peterpandong@micron.com>
 */

#define pr_fmt(fmt)	"nand: " fmt

#include <stdint.h>
#include "spi_nand.h"
#include "spi_nor.h"
#include "dw_spi.h"
#include "timer.h"
#include "trace.h"
#include "printf.h"
#include "boot.h"
#include "board.h"

/**
 * nanddev_isbad() - Check if a block is bad
 * @nand: NAND device
 * @pos: position pointing to the block we want to check
 *
 * Return: true if the block is bad, false otherwise.
 */
bool nanddev_isbad(struct spinand_device *nand, const u32 pos)
{
	if (nanddev_bbt_is_initialized(nand)) {
		unsigned int entry;
		int status;

		entry = nanddev_bbt_pos_to_entry(nand, pos);
		status = nanddev_bbt_get_block_status(nand, entry);
		printf("nanddev_isbad read status %d\r\n", status);
		/* Lazy block status retrieval */
		if (status == NAND_BBT_BLOCK_STATUS_UNKNOWN) {
			printf("check pos %x is bad block\r\n",pos);
			if (spinand_block_isbad(nand->flash_type, pos))
				status = NAND_BBT_BLOCK_FACTORY_BAD;
			else
				status = NAND_BBT_BLOCK_GOOD;

			printf("set bad block status %d\r\n", status);
			nanddev_bbt_set_block_status(nand, entry, status);
		}

		if (status == NAND_BBT_BLOCK_WORN ||
		    status == NAND_BBT_BLOCK_FACTORY_BAD)
			return true;

		return false;
	}

	return spinand_block_isbad(nand->flash_type, pos);
}

/**
 * nanddev_markbad() - Mark a block as bad
 * @nand: NAND device
 * @pos: position of the block to mark bad
 *
 * Mark a block bad. This function is updating the BBT if available and
 * calls the low-level markbad hook (nand->ops->markbad()).
 *
 * Return: 0 in case of success, a negative error code otherwise.
 */
int nanddev_markbad(struct spinand_device *nand, u32 pos)
{
	unsigned int entry;
	int ret = 0;

	if (nanddev_isbad(nand, pos))
		return 0;

	ret = spinand_block_markbad(nand->flash_type, pos);
	if (ret)
		printf("failed to write BBM to block @%llx (err = %d)\n",
			pos, ret);

	if (!nanddev_bbt_is_initialized(nand))
		return -1;

	entry = nanddev_bbt_pos_to_entry(nand, pos);
	ret = nanddev_bbt_set_block_status(nand, entry, NAND_BBT_BLOCK_WORN);
	if (ret)
		return ret;

	ret = nanddev_bbt_update(nand);

	return ret;
}

/**
 * nanddev_isreserved() - Check whether an eraseblock is reserved or not
 * @nand: NAND device
 * @pos: NAND position to test
 *
 * Checks whether the eraseblock pointed by @pos is reserved or not.
 *
 * Return: true if the eraseblock is reserved, false otherwise.
 */
bool nanddev_isreserved(struct spinand_device *nand, const u32 pos)
{
	unsigned int entry;
	int status;

	if (!nanddev_bbt_is_initialized(nand))
		return false;

	/* Return info from the table */
	entry = nanddev_bbt_pos_to_entry(nand, pos);
	status = nanddev_bbt_get_block_status(nand, entry);
	return status == NAND_BBT_BLOCK_RESERVED;
}

/**
 * nanddev_erase() - Erase a NAND portion
 * @nand: NAND device
 * @pos: position of the block to erase
 *
 * Erases the block if it's not bad.
 *
 * Return: 0 in case of success, a negative error code otherwise.
 */
int nanddev_erase(struct spinand_device *nand, const u32 pos)
{

#ifdef SPINAND_RW_BB_SKIPPED
	if (nanddev_isbad(nand, pos) || nanddev_isreserved(nand, pos)) {
		printf("attempt to erase a bad/reserved block @%08x\n",
			pos);
#ifdef SPINAND_ER_BB_SKIPPED
		return -EIO;
#else
		if (nanddev_isreserved(nand, pos))
			return -EIO;

		/* remove bad block from BBT */
		unsigned int entry = nanddev_bbt_pos_to_entry(nand, pos);
		nanddev_bbt_set_block_status(nand, entry,
					     NAND_BBT_BLOCK_STATUS_UNKNOWN);
#endif
	}
#endif

	return spinand_erase_inner(nand->flash_type, pos);
}

int spinand_write(u32 flash_type, u32 addr, u32 nbytes, char *pbuf)
{
	u32 blk_offset, blk_remain, i;
	u32 offset;
#ifdef SPINAND_RW_BB_SKIPPED
	u8 bb_num = 0;
#endif
	int ret = 0;

	for (i = 0; i < nbytes; ) {
		offset = addr + i;
#ifdef SPINAND_RW_BB_SKIPPED
		while (nanddev_isbad(&spinand, offset)) {
			offset += spinand.erasesize;
			if ((offset + nbytes) >= (spinand.erasesize * spinand.blocknum)) {
				printf("Offset&nbytes exceeds the total size (0x%x)\n",
				(spinand.erasesize * spinand.blocknum));
				ret = -1;
				break;
			}
			bb_num++;
			if(bb_num > spinand.maxBBnum) {
				printf("Exceeds the maximum number of bad blocks. %d\n",
				spinand.maxBBnum);
				ret = -1;
				break;
			}

		}
		if (ret)
			break;
#endif
		blk_offset = offset & (spinand.erasesize - 1);
		/* the size of data remaining on the first block */
		blk_remain = (spinand.erasesize - blk_offset) < (nbytes - i) ? \
		(spinand.erasesize - blk_offset) : (nbytes - i);

		ret = spinand_write_blk(flash_type, offset, blk_remain, pbuf + i);
		if (ret < 0)
			break;

		i += blk_remain;
	}

	return ret;
}

int spinand_read(u32 flash_type, u32 addr, u32 nbytes, char *pbuf)
{
	u32 blk_offset, blk_remain, i;
	u32 offset;
#ifdef SPINAND_RW_BB_SKIPPED
	u16 bb_num = 0;
#endif
	int ret = 0;

	for (i = 0; i < nbytes; ) {
		offset = addr + i;
#ifdef SPINAND_RW_BB_SKIPPED
		while (nanddev_isbad(&spinand, offset)) {
			offset += spinand.erasesize;
			if ((offset + nbytes) >= (spinand.erasesize * spinand.blocknum)) {
				printf("Offset&nbytes exceeds the total size (0x%x)\n",
				(spinand.erasesize * spinand.blocknum));
				ret = -1;
				break;
			}
			bb_num++;
			if(bb_num > spinand.maxBBnum) {
				printf("Exceeds the maximum number of bad blocks. %d\n",
				spinand.maxBBnum);
				ret = -1;
				break;
			}

		}
		if (ret)
			break;
#endif
		blk_offset = offset & (spinand.erasesize - 1);
		/* the size of data remaining on the first block */
		blk_remain = (spinand.erasesize - blk_offset) < (nbytes - i) ? \
		(spinand.erasesize - blk_offset) : (nbytes - i);

		ret = spinand_read_blk(flash_type, offset, blk_remain, pbuf + i);
		if (ret < 0) {
			trace(NAND, NAND_READ_DATA_FAIL);
			break;
		}

		i += blk_remain;
	}

	return ret;
}

int spinand_erase(u32 flash_type, u32 addr, u32 nblk_size)
{
	int ret = 0;
	u32 offset, len;
#ifdef SPINAND_RW_BB_SKIPPED
	u16 bb_num = 0;
#endif

	if (0u != addr % spinand.erasesize)
	{
		printf("Offset not aligned with a block (0x%x)\n", spinand.erasesize);
		return -1;
	}

	if (0u != nblk_size % spinand.erasesize)
	{
		printf("Size not a multiple of a block (0x%x)\n", spinand.erasesize);
		return -1;
	}

	offset = addr;
	len = nblk_size;
	while(len)
	{
		ret = nanddev_erase(&spinand, offset);
		if (ret) {
			/* Abort if its not a bad block error */
			if (ret != -EIO)
				break;
#ifdef SPINAND_RW_BB_SKIPPED
			printf("Skipping bad block at 0x%08x\n", offset);
			bb_num++;
			if(bb_num > spinand.maxBBnum) {
				printf("Exceeds the maximum number of bad blocks. %d\n",
				spinand.maxBBnum);
				ret = -1;
				break;
			}
			len += spinand.erasesize;
#endif
		}
		offset += spinand.erasesize;
		len -= spinand.erasesize;
	}

	if(ret && ret != -EIO)
		ret = -1;
	else
		ret = 0;

	return ret;
}

#if SPINAND_TEST
int spinand_test(u32 flash_type, int n)
{
	int ret;
	u32 addr = 0;
	u8 buf[4096];
	u8 rdbuf[4096];
	for(int i = 0; i<4096; i++) {
		buf[i] = (u8)(i*n);
		rdbuf[i] = 0x5a;
	}
	printf("spinand_erase addr %x len %x\r\n", addr, spinand.erasesize);
	ret = spinand_erase(flash_type, addr, spinand.erasesize);
	if(ret < 0) {
		printf("spinand_erase ret = %d \r\n", ret);
		return ret;
	}
	printf("spinand_write addr %x len 4096\r\n", addr);
    spinand_write(flash_type, addr, 4096, (char *)buf);
	if(ret < 0) {
		printf("spinand_write ret = %d \r\n", ret);
		return ret;
	}
	printf("spinand_read addr %x len 4096\r\n", addr);
	spinand_read(flash_type, addr, 4096, (char *)rdbuf);
	if(ret < 0) {
		printf("spinand_read ret = %d \r\n", ret);
		return ret;
	}
	printf("dump readdata:\r\n");
	for(int i = 0; i<4096; i++)
		printf("%x ", rdbuf[i]);
	printf("\r\nspinand finish!\r\n");
	//while(1);
	return 0;
}
#endif

int spinand_init(u32 flash_type, u32 clk, u32 buswidth)
{
	int ret;

	ret = spinand_init_inner(flash_type, clk, buswidth);
	if (ret)
		return ret;

	ret = nanddev_bbt_init(&spinand);
#if SPINAND_TEST
	//nanddev_markbad(&spinand, 0x0);
	spinand_test(flash_type, 2);
#endif
	return ret;
}

/**
 * nanddev_cleanup() - Release resources allocated in nanddev_init()
 * @nand: NAND device
 *
 * Basically undoes what has been done in nanddev_init().
 */
int spinand_deinit(u32 flash_type)
{
	int ret;

	ret = spinand_deinit_inner(flash_type);
	if (ret)
		return ret;
	if (nanddev_bbt_is_initialized(&spinand))
		nanddev_bbt_cleanup(&spinand);
	return 0;
}
