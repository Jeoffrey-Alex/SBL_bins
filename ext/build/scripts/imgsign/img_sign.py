import os
import sys
import rsa
import ctypes
import traceback
import struct
import subprocess
import re
import ctypes

def print_usage():
    print('\nimg_sign.py -i <img_file> -pub <public_key_file(*.pem)> -prv <private_key_file(*.pem)> -o <out_file> -cap <capability> -pre <per_img_size>')
    print('  -i   :  input original img file path')
    print('  -pub :  input rsa public key file (*.pem) path')
    print('  -prv :  input rsa private key file (*.pem) path')
    print('  -o   :  output new img file\n')
    print('  -t   :  input ax_gzip_tool path\n')
    print('  -cap  :  input capability of header field\n')
    print('  -pre  :  input pre-load img size\n')
    print('  -flash:  input flash name\n')

'''
struct img_header{
    u32 check_sum;//0x00
    u32 magic_data;//0x04, should be 0x55543322
    u32 capability;
    u32 pre_img_size; //Possibly part of the image size is loaded in romcode
    u32 img_check_sum;
    u32 img_size;
    u32 ddr_bin_offset;
    u32 reserved0[121];
    /* location is 512 byte */
    u32 key_n_header;
    u32 rsa_key_n[96];
    u32 key_e_header;
    u32 rsa_key_e;
    u32 sig_header;
    u32 signature[96];
    u32 reserved1[60];
}

/* img_header capbility bit field */
#define IMG_GZIP_EN                             (1 << 0)
#define RSA_3072_MODE                           (1 << 1)
#define IMG_CIPHER_ENABLE                       (1 << 2)
'''

FIRST_HEAD_SIZE=0x200
IMG_HEADER_SIZE=0x600

class img_header(ctypes.Structure):
    _pack_ = 4
    _fields_ = [
        ("check_sum", ctypes.c_uint),
        ("magic_data", ctypes.c_uint),
        ("capability", ctypes.c_uint),
        ("pre_img_size", ctypes.c_uint),
        ("img_check_sum", ctypes.c_uint),
        ("img_size", ctypes.c_uint),
        ("ddr_bin_offset", ctypes.c_uint),
        ("reserved0", ctypes.c_uint*121),
        ("key_n_header", ctypes.c_uint),
        ("rsa_key_n", ctypes.c_uint8*384),
        ("key_e_header", ctypes.c_uint),
        ("rsa_key_e", ctypes.c_uint8*4),
        ("sig_header", ctypes.c_uint),
        ("signature", ctypes.c_uint8*384),
        ("reserved1", ctypes.c_uint*60),
    ]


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

def copy_data_by_bytes(src, dst, length, dst_offset= 0, revers=False, flag=False):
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
                if flag:
                    dst[dst_offset + i] = ctypes.c_uint8((src[i]))
                else:
                    dst[dst_offset + i] = ctypes.c_uint8(ord(src[i]))

def get_flash_info(flash_config):
    flash_type = None
    flash_buswidth = None
    if flash_config != None:
        from generate_spi_mem_op import GenerateSpiMemOp
        current_script_dir = os.path.dirname(os.path.abspath(__file__))
        flash_config_path = os.path.join(os.path.dirname(current_script_dir), "flash_config", flash_config) + ".yaml"
        spi_mem_ops = GenerateSpiMemOp(flash_config_path, 20)
        flash_type = spi_mem_ops.GetFlashType()
        config = spi_mem_ops.config['config']
        if flash_type == "nand":
            flash_buswidth = config.get('nand_buswidth')
        elif flash_type == "nor" or flash_type == "hyper":
            flash_buswidth = config.get('nor_buswidth')
        elif flash_type == "mmc" or flash_type == "mmc_boot":
            flash_buswidth = config.get('mmc_buswidth')
    return flash_type, flash_buswidth


def get_pre_img_size_limit(flash_type, flash_buswidth):
    if flash_type == "nor" and flash_buswidth == 4:
        return 200*1024
    if flash_type == "nand" and flash_buswidth == 8:
        return 100*1024
    if flash_type == "mmc" and flash_buswidth == 8:
        return 200*1024
    if flash_type == "mmc" and flash_buswidth == 4:
        return 100*1024
    return 0


def do_gzip(gzip_tool, file):
    if not os.path.exists(gzip_tool):
        print("gzip_tool not exit")
        return False
    if not os.path.exists(file):
        print("gzip file not exit")
        return False

    command = f"{gzip_tool} -9 {file}"

    process = subprocess.Popen(command, shell=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    output, error = process.communicate()

    match = re.search(r"output file: (.*)", output.decode())
    if match:
        #print("zipfile:",match.group(1))
        return match.group(1)
    else:
        print("gzip fial")
        return False


def do_img(in_file, pub_file, prv_file, out_file, capability, pre_img_size=0, ddr_bin_offset=0, gzip_tool_file=None, flash_type=None, flash_buswidth=None):
    # load pub and private key file
    try:
        with open(pub_file, 'rb') as f:
            pub_key = rsa.PublicKey.load_pkcs1(f.read())

        with open(prv_file, 'rb') as f:
            prv_key = rsa.PrivateKey.load_pkcs1(f.read())
    except:
        print('[error] load public or private key file failed\n')
        print(sys.exc_info())
        print(traceback.format_exc())
        return False

    try:
        with open(in_file, 'rb') as f:
            file_data = f.read()
    except:
        print('[error] load image file failed\n')
        print(sys.exc_info())
        print(traceback.format_exc())
        return False

    # calc img check sum
    in_size = os.path.getsize(in_file)
    check_sum = ctypes.c_uint32(0)
    for i in range(0, in_size//4):
        data = file_data[4*i] + (file_data[4*i + 1] << 8) + (file_data[4*i + 2] << 16) + (file_data[4*i + 3] << 24)
        check_sum.value += ctypes.c_uint32(data).value

    hdr = img_header()
    hdr.capability = capability
    hdr.ddr_bin_offset = ddr_bin_offset

    # gzip img
    if (capability & 0x1) > 0:
        gzip_file = do_gzip(gzip_tool_file, in_file)
        if gzip_file == False:
            print('gzip img fail\n')
            return False
        in_file = gzip_file
        try:
            with open(in_file, 'rb') as f:
                file_data = f.read()
        except:
            print('[error] load image gzip file failed\n')
            print(sys.exc_info())
            print(traceback.format_exc())
            return False

    # load in file data
    header_size = IMG_HEADER_SIZE
    in_size = os.path.getsize(in_file)
    PKG_SIZE = header_size + in_size

    out_data = (ctypes.c_uint8 * PKG_SIZE)(0) #清0

    img_size = in_size #bin的大小
    pre_img_size_limit = get_pre_img_size_limit(flash_type, flash_buswidth)
    if pre_img_size > pre_img_size_limit:
        pre_img_size = pre_img_size_limit
    if pre_img_size > img_size:
        pre_img_size = img_size

    hdr.pre_img_size = pre_img_size

    copy_data_by_bytes(file_data, out_data, in_size, header_size)

    # construct sbl_header
    rsa_3072_mode = capability & 0x2
    hdr.magic_data = 0x55543322
    if rsa_3072_mode > 0:
        hdr.key_n_header = 0x02000c00
        hdr.sig_header = 0x01000c00
    else:
        hdr.key_n_header = 0x02000800
        hdr.sig_header = 0x01000800
    hdr.key_e_header = 0x02010020
    hdr.img_size = in_size
    hdr.img_check_sum = check_sum.value

    key_e_header = (ctypes.c_uint8 * 4)(0)
    for i in range(4):
        key_e_header[i] = (hdr.key_e_header >> (i*8)) & 0xff
    pub_e = to_bytes(pub_key.e, 4, byteorder='little')
    if rsa_3072_mode > 0:
        pub_n = to_bytes(pub_key.n, 384, byteorder='little')
        copy_data_by_bytes(pub_n, hdr.rsa_key_n, 384)
        copy_data_by_bytes(pub_e, hdr.rsa_key_e, 4)
    else:
        pub_n = to_bytes(pub_key.n, 256, byteorder='little')
        copy_data_by_bytes(pub_n, hdr.rsa_key_n, 256)
        copy_data_by_bytes(key_e_header, hdr.rsa_key_n, 4, 256)
        copy_data_by_bytes(pub_e, hdr.rsa_key_n, 4, 260)
        hdr.key_e_header = 0

    # sign data
    _message = file_data
    signature = rsa.sign(_message, prv_key, 'SHA-256')
    if rsa_3072_mode > 0:
        copy_data_by_bytes(signature, hdr.signature, 384, 0, True)
    else:
        copy_data_by_bytes(signature, hdr.signature, 256, 0, True)

    # verify test
    try:
        ret = rsa.verify(_message, signature, pub_key)
    except e:
        print('[error] verify failed\n')
        print(sys.exc_info())
        print(traceback.format_exc())
        exit(-1)

    # put hdr in first 1.5k
    p = ctypes.cast(ctypes.pointer(hdr), ctypes.POINTER(ctypes.c_uint8 * header_size))
    for i in range(header_size):
        out_data[i] = p.contents[i]

    # calc first header check sum
    header_check_sum = ctypes.c_uint32(0)
    for i in range(2, (FIRST_HEAD_SIZE-8)//4):
        data = out_data[4*i] + (out_data[4*i + 1] << 8) + (out_data[4*i + 2] << 16) + (out_data[4*i + 3] << 24)
        header_check_sum.value += ctypes.c_uint32(data).value

    # update check sum in buffer
    p = ctypes.cast(ctypes.pointer(header_check_sum), ctypes.POINTER(ctypes.c_uint8 * 4))
    for i in range(4):
        out_data[i] = p.contents[i]

    # save data to out file
    try:
        with open(out_file, 'wb') as f:
            f.write(out_data)
    except:
        print('[error] create img sign file failed\n')
        print(sys.exc_info())
        print(traceback.format_exc())
        return False
    return True


if __name__ == '__main__':

    in_file = None
    pub_file = None
    prv_file = None
    out_file = None
    gzip_tool_file = None
    capability=0
    pre_img_size=0
    ddr_bin_offset=0
    flash_config=None
    flash_type=None
    flash_buswidth=None

    if len(sys.argv) < 13:
        print('[error] param is invalid\n')
        print_usage()
        exit(-1)

    for i in range(1, len(sys.argv)):
        if sys.argv[i] == '-i':
            in_file = sys.argv[i+1]
        elif sys.argv[i] == '-pub':
            pub_file = sys.argv[i+1]
        elif sys.argv[i] == '-prv':
            prv_file = sys.argv[i+1]
        elif sys.argv[i] == '-o':
            out_file = sys.argv[i + 1]
        elif sys.argv[i] == '-t':
            gzip_tool_file = sys.argv[i + 1]
        elif sys.argv[i] == '-cap':
            capability = int(sys.argv[i + 1], 16)
        elif sys.argv[i] == '-pre':
            pre_img_size = int(sys.argv[i + 1], 16)
        elif sys.argv[i] == '-ddrbin':
            ddr_bin_offset = int(sys.argv[i + 1], 10)
        elif sys.argv[i] == '-flash':
            try:
                flash_config = sys.argv[i + 1]
            except:
                flash_config = None

    if in_file is None or pub_file is None or prv_file is None or out_file is None:
        print('[error] param is invalid\n')
        print_usage()
        exit(-1)
    if (not os.path.exists(in_file)) or (not os.path.exists(pub_file)) or (not os.path.exists(prv_file)):
        print('[error] sign input file does not exist\n')
        exit(-1)
    flash_type, flash_buswidth = get_flash_info(flash_config)
    '''
    # test
    in_file = 'D:/fdl1.bin'
    pub_file = 'D:/public.pem'
    prv_file = 'D:/private.pem'
    out_file = 'D:/fdl1_sign.bin'
    '''
    ret = do_img(in_file, pub_file, prv_file, out_file, capability, pre_img_size, ddr_bin_offset, gzip_tool_file, flash_type, flash_buswidth)
    if ret:
        print('sign complete')
