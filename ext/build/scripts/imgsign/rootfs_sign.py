import os
import sys
import rsa
import ctypes
import traceback
import struct
import hashlib

def print_usage():
    print('\nrootfs_sign.py -i <rootfs_file> -prv <private_key_file(*.pem)> -tree <hash_tree> -root <root_hash> -o <out_file>')
    print('  -i   :  input file path')
    print('  -prv :  input rsa private key file (*.pem) path')
    print('  -tree :  input hash tree path')
    print('  -root :  input root hash path')
    print('  -o   :  output new signed file')

class Verity_Header(ctypes.Structure):
    _pack_ = 4
    _fields_ = [
        ("magic", ctypes.c_uint32),
        ("version", ctypes.c_uint32),
        ("root_hash_ofs", ctypes.c_int32),
        ("root_hash_size", ctypes.c_int32),
        ("signature_ofs", ctypes.c_int32),
        ("signature_size", ctypes.c_int32),
        ("hash_tree_ofs", ctypes.c_int32),
        ("hash_tree_size", ctypes.c_int32),
        ("reseved", ctypes.c_uint8 * 96),
    ]

def copy_data_by_bytes(src, dst, length, dst_offset= 0, revers=False):
    if sys.version > '3':
        for i in range(length):
            if revers:
                dst[dst_offset + i] = ctypes.c_uint8(src[length - i - 1])
            else:
                dst[dst_offset + i] = ctypes.c_uint8(src[i])
    else:
        for i in range(length):
            if revers:
                dst[dst_offset + i] = ctypes.c_uint8(ord(src[length - i - 1]))
            else:
                dst[dst_offset + i] = ctypes.c_uint8(ord(src[i]))

def to_bytes(n, length, byteorder='big'):
    if sys.version > '3':
        return n.to_bytes(length, byteorder=byteorder, signed=False)
    else:
        if byteorder == 'big':
            data = b''
            for i in reversed(range(length)):
                d = (n >> i * 8) & 0xff
                data += struct.pack("B", d)
            return data
        else:
            data = b''
            for i in range(length):
                d = (n >> i * 8) & 0xff
                data += struct.pack("B", d)
            return data

def make_image(input_file, prv_file, hash_tree, root_hash, output_file):
    # load private key file
    try:
        with open(prv_file, 'rb') as f:
            prv_key = rsa.PrivateKey.load_pkcs1(f.read())
    except:
        print('[error] load private key file failed\n')
        print(sys.exc_info())
        print(traceback.format_exc())
        return False

    # load input file data
    input_size = os.path.getsize(input_file)
    try:
        with open(input_file, 'rb') as f:
            input_data = f.read()
    except:
        print('[error] load input file failed\n')
        print(sys.exc_info())
        print(traceback.format_exc())
        return False

    hash_tree_size = os.path.getsize(hash_tree)
    try:
        with open(hash_tree, 'rb') as f:
            hash_tree_data = f.read()
    except:
        print('[error] load hash_tree file failed\n')
        print(sys.exc_info())
        print(traceback.format_exc())
        return False

    root_hash_size = os.path.getsize(root_hash)
    try:
        with open(root_hash, 'rb') as f:
            root_hash_data = f.read()
    except:
        print('[error] load root_hash file failed\n')
        print(sys.exc_info())
        print(traceback.format_exc())
        return False

    verity_hdr = Verity_Header();
    verity_hdr.magic = 0xb001b001
    verity_hdr.version = 1
    verity_hdr.root_hash_ofs = sys.getsizeof(verity_hdr)
    verity_hdr.root_hash_size = root_hash_size

    # sign data
    signature = rsa.sign(root_hash_data, prv_key, 'SHA-256')
    verity_hdr.signature_ofs = sys.getsizeof(verity_hdr) + root_hash_size
    verity_hdr.signature_size = len(signature)

    verity_hdr.hash_tree_ofs = 4096
    verity_hdr.hash_tree_size = hash_tree_size

    out_data = (ctypes.c_uint8 * 4096)(0)
    p = ctypes.cast(ctypes.pointer(verity_hdr), ctypes.POINTER(ctypes.c_uint8 * sys.getsizeof(verity_hdr)))
    for i in range(sys.getsizeof(verity_hdr)):
        out_data[i] = p.contents[i]
    copy_data_by_bytes(root_hash_data, out_data, root_hash_size, verity_hdr.root_hash_ofs)
    copy_data_by_bytes(signature, out_data, verity_hdr.signature_size, verity_hdr.signature_ofs)

    # save data to out file
    try:
        with open(output_file, 'wb') as f:
            f.write(input_data)
            f.write(out_data)
            f.write(hash_tree_data)
        return True
    except:
        print('[error] create boot image file failed\n')
        print(sys.exc_info())
        print(traceback.format_exc())
        return False

if __name__ == '__main__':

    input_file = None
    prv_file = None
    hash_tree = None
    root_hash = None
    output_file = None

    for i in range(1, len(sys.argv)):
        if sys.argv[i] == '-i':
            input_file = sys.argv[i+1]
        elif sys.argv[i] == '-prv':
            prv_file = sys.argv[i+1]
        elif sys.argv[i] == '-tree':
            hash_tree = sys.argv[i+1]
        elif sys.argv[i] == '-root':
            root_hash = sys.argv[i + 1]
        elif sys.argv[i] == '-o':
            output_file = sys.argv[i + 1]

    if input_file is None or prv_file is None or hash_tree is None or root_hash is None or output_file is None:
        print('[error] param is invalid\n')
        print_usage()
        exit(-1)
    if (not os.path.exists(input_file)) or (not os.path.exists(prv_file)):
        print('[error] sign input file does not exist\n')
        exit(-1)

    ret = make_image(input_file, prv_file, hash_tree, root_hash, output_file)
    if ret:
        print('rootfs image sign complete')