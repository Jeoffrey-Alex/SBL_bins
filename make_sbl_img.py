"""
Build the flashable SBL image (sbl.img) from the SEGGER build output (sbl.bin).

Wraps the SDK's own imgsign/sbl_sign.py with the same arguments the SDK Makefile
uses for PLAT=demo_nor_nand (SBL_FLASH=NOR, SUPPORT_AB=TRUE, SECURE_BOOT=FALSE),
with two local differences, because the SDK package ships without its tools/ folder:

  * RSA keys: SDK keys (tools/imgsign/*.pem) are missing. By default a local
    RSA-2048 test key pair is generated in ./keys/. That is fine while secure boot
    is OFF (SECURE_BOOT=FALSE). Pass --pub/--prv to use official keys instead.
  * gzip: tools/ax_gzip_tool/ax_gzip is missing, so IMG_GZIP_EN is cleared and the
    image is stored uncompressed (ROM loads it raw). Size limit is 126.5 KB.

Usage:
    python make_sbl_img.py                      # -> Output/demo_nor_nand/Exe/sbl.img
    python make_sbl_img.py --pub X.pem --prv Y.pem
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SDK_BUILD = os.path.join(HERE, "ext", "build")   # copy of the SDK build/build parts used here
IMGSIGN = os.path.join(SDK_BUILD, "scripts", "imgsign")
PARTS_JSON = os.path.join(SDK_BUILD, "platforms", "axera", "demo_nor_nand", "partitions.json")
HSM_FW = os.path.join(IMGSIGN, "eip130_fw.bin")
EXE_DIR = os.path.join(HERE, "Output", "demo_nor_nand", "Exe")

# Same as SDK Makefile: CAPABILITY 0x7F57FE (SUPPORT_GZIPD) | 0x40000000 (CONFIG_MANAGE_AB)
CAPABILITY = 0x7F57FE | 0x40000000
SECURITY_ATTR = 0x0           # SECURE_BOOT=FALSE, RSA2048
SBL_FLASH = "NOR"
IMG_GZIP_EN = 1 << 22


def ensure_test_keys(key_dir):
    import rsa
    pub = os.path.join(key_dir, "public.pem")
    prv = os.path.join(key_dir, "private.pem")
    if not (os.path.exists(pub) and os.path.exists(prv)):
        os.makedirs(key_dir, exist_ok=True)
        print("generating RSA-2048 test key pair in", key_dir)
        pk, sk = rsa.newkeys(2048)
        with open(pub, "wb") as f:
            f.write(pk.save_pkcs1())
        with open(prv, "wb") as f:
            f.write(sk.save_pkcs1())
    return pub, prv


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-i", default=os.path.join(EXE_DIR, "sbl.bin"))
    ap.add_argument("-o", default=os.path.join(EXE_DIR, "sbl.img"))
    ap.add_argument("--pub")
    ap.add_argument("--prv")
    a = ap.parse_args()

    if a.pub and a.prv:
        pub, prv = a.pub, a.prv
    else:
        pub, prv = ensure_test_keys(os.path.join(HERE, "keys"))

    sys.path.insert(0, IMGSIGN)
    import sbl_sign
    import generate_spi_mem_op

    # no ax_gzip tool available -> force IMG_GZIP_EN off (NOR.yaml turns it on)
    orig = generate_spi_mem_op.GenerateSpiMemOp.GetCapability
    generate_spi_mem_op.GenerateSpiMemOp.GetCapability = lambda self, c: orig(self, c) & ~IMG_GZIP_EN

    ok = sbl_sign.do_sbl(a.i, pub, prv, a.o, HSM_FW, CAPABILITY & ~IMG_GZIP_EN, SECURITY_ATTR,
                         None, SBL_FLASH, PARTS_JSON)
    if not ok:
        sys.exit("sbl.img generation FAILED")
    print("sign complete ->", a.o, "(%d bytes)" % os.path.getsize(a.o))


if __name__ == "__main__":
    main()
