import os
import sys
import ctypes
import traceback
import struct
import binascii
import base64
from Crypto.Cipher import AES

def print_usage():
    print('\nimg_aes.py -i <img_file> -o <out_file> -k <aes_key_file> -sbl')
    print('  -i   :  input image file path')
    print('  -o   :  output new image file\n')
    print('  -k   :  input aes key path\n')
    print('  -sbl :  use for sbl image\n')

'''
struct sbl_header{
    u32 check_sum;//0x00
    u32 magic_data;//0x04, should be 0x55543322
    u32 capability;
    u32 img_size;
    u32 img_check_sum;
    u32 reserved0[14];
    u32 security_attr;
    u32 reserved1[364];
}

/* sbl_header security_attr bit field */
#define RSA_3072_MODE                           (1 << 0)
#define SW_SECUREBOOT_ENABLE                    (1 << 1)
#define IMG_CIPHER_ENABLE                       (1 << 2)
#define CE_CLK_UP_MODE                          (1 << 3)

struct img_header{
    u32 check_sum;//0x00
    u32 magic_data;//0x04, should be 0x55543322
    u32 capability;
    u32 pre_img_size; //Possibly part of the image size is loaded in romcode
    u32 img_check_sum;
    u32 img_size;
    u32 reserved[378];
}

/* img_header capbility bit field */
#define IMG_GZIP_EN                             (1 << 0)
#define RSA_3072_MODE                           (1 << 1)
#define IMG_CIPHER_ENABLE                       (1 << 2)
'''

FIRST_HEAD_SIZE=0x200
IMG_HEADER_SIZE=0x600
class sbl_header(ctypes.Structure):
    _pack_ = 4
    _fields_ = [
        ("check_sum", ctypes.c_uint),
        ("magic_data", ctypes.c_uint),
        ("capability", ctypes.c_uint),
        ("img_size", ctypes.c_uint),
        ("img_check_sum", ctypes.c_uint),
        ("reserved0", ctypes.c_uint*14),
        ("security_attr", ctypes.c_uint),
        ("reserved1", ctypes.c_uint*364)
    ]

class img_header(ctypes.Structure):
    _pack_ = 4
    _fields_ = [
        ("check_sum", ctypes.c_uint),
        ("magic_data", ctypes.c_uint),
        ("capability", ctypes.c_uint),
        ("pre_img_size", ctypes.c_uint),
        ("img_check_sum", ctypes.c_uint),
        ("img_size", ctypes.c_uint),
        ("reserved", ctypes.c_uint*378)
    ]

def get_aes_key(key_file):
    with open(key_file) as f:
        key_str = f.read().strip()
    key = binascii.unhexlify(key_str)
    return key

def do_aes_encrypt(in_file, out_file, key_file, is_sbl: bool):
    try:
        with open(in_file, 'rb') as f:
            file_data = f.read()
    except:
        print('[error] load image file failed\n')
        print(sys.exc_info())
        print(traceback.format_exc())
        return False
    if is_sbl:
        hdr = sbl_header.from_buffer_copy(file_data[:IMG_HEADER_SIZE])
        hdr.security_attr = hdr.security_attr | (1 << 2)
    else:
        hdr = img_header.from_buffer_copy(file_data[:IMG_HEADER_SIZE])
        hdr.capability = hdr.capability | (1 << 2)
    in_size = hdr.img_size
    hdr.check_sum = hdr.check_sum + (1 << 2)
    in_data = file_data[IMG_HEADER_SIZE:IMG_HEADER_SIZE+in_size-(in_size%16)]
    key = get_aes_key(key_file)
    crypto = AES.new(key, AES.MODE_ECB)
    out_data = crypto.encrypt(in_data)

    out_data = bytes(hdr) + out_data + file_data[IMG_HEADER_SIZE+in_size-(in_size%16):]
    with open(out_file, 'wb') as f:
        f.write(out_data)
    return True


if __name__ == '__main__':

    in_file = None
    out_file = None
    key_file = None
    is_sbl = False

    if len(sys.argv) < 7:
        print('[error] param is invalid\n')
        print_usage()
        exit(-1)

    for i in range(1, len(sys.argv)):
        if sys.argv[i] == '-i':
            in_file = sys.argv[i+1]
        elif sys.argv[i] == '-o':
            out_file = sys.argv[i + 1]
        elif sys.argv[i] == '-k':
            key_file = sys.argv[i + 1]
        elif sys.argv[i] == '-sbl':
            is_sbl = True

    if in_file is None or out_file is None or key_file is None:
        print('[error] param is invalid\n')
        print_usage()
        exit(-1)


    ret = do_aes_encrypt(in_file, out_file, key_file, is_sbl)
    if ret:
        print('aes complete')
