#!/usr/bin/env python3
#
# Convert key files used by image signing/eFuse flows.
#
# Supported inputs:
#   - RSA public/private PEM key -> N || E binary blob
#   - AES-256 text key           -> raw 32-byte binary key
#

import argparse
import re
import subprocess
import sys
from pathlib import Path


KEY_TYPE_RSA_PUBKEY = "rsa-pubkey"
KEY_TYPE_AES_256 = "aes-256"


def run_openssl(args):
    cmd = ["openssl", "rsa"] + args
    return subprocess.run(cmd, text=True, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, check=True).stdout


def read_rsa_key(pem_file):
    modes = (
        ["-pubin", "-in", pem_file],
        ["-RSAPublicKey_in", "-in", pem_file],
        ["-in", pem_file],
    )

    last_error = None
    for mode in modes:
        try:
            modulus = run_openssl(mode + ["-noout", "-modulus"])
            text = run_openssl(mode + ["-text", "-noout"])
            return modulus, text
        except subprocess.CalledProcessError as ex:
            last_error = ex.stderr.strip()

    raise RuntimeError("failed to read RSA PEM key: %s" % last_error)


def parse_modulus(modulus_text):
    match = re.search(r"^Modulus=([0-9a-fA-F]+)$", modulus_text, re.M)
    if not match:
        raise RuntimeError("failed to parse RSA modulus")

    n = bytes.fromhex(match.group(1))
    if len(n) not in (256, 384):
        raise RuntimeError("unsupported RSA modulus size %d, expected 256 or 384" %
                           len(n))
    return n


def parse_exponent(text):
    match = re.search(r"Exponent:\s*([0-9]+)", text)
    if not match:
        raise RuntimeError("failed to parse RSA public exponent")

    e = int(match.group(1), 10)
    if e <= 0:
        raise RuntimeError("invalid RSA public exponent %d" % e)

    e_bytes = e.to_bytes((e.bit_length() + 7) // 8, "big")
    if len(e_bytes) > 4:
        raise RuntimeError("unsupported RSA public exponent size %d, max 4" %
                           len(e_bytes))
    return e, e_bytes


def convert_rsa_pubkey(input_file, exponent_width=None):
    modulus_text, key_text = read_rsa_key(str(input_file))
    n = parse_modulus(modulus_text)
    e, e_bytes = parse_exponent(key_text)

    if exponent_width:
        if len(e_bytes) > exponent_width:
            raise RuntimeError("exponent needs %d bytes, cannot fit in %d" %
                               (len(e_bytes), exponent_width))
        e_bytes = e.to_bytes(exponent_width, "big")

    return {
        "type": KEY_TYPE_RSA_PUBKEY,
        "blob": n + e_bytes,
        "layout": "N || E, big-endian",
        "default_output": "rsa_pub_efuse.bin",
        "default_array_name": "rsa_pub_efuse",
        "details": (
            ("modulus size", len(n)),
            ("exponent", e),
            ("exponent size", len(e_bytes)),
        ),
    }


def convert_aes_256(input_file):
    text = Path(input_file).read_text()
    hex_text = "".join(re.findall(r"[0-9a-fA-F]", text))

    if len(hex_text) != 64:
        raise RuntimeError("AES-256 key must contain exactly 64 hex digits, got %d" %
                           len(hex_text))

    key = bytes.fromhex(hex_text)
    return {
        "type": KEY_TYPE_AES_256,
        "blob": key,
        "layout": "raw AES-256 key bytes",
        "default_output": "aes-256.bin",
        "default_array_name": "aes_key_efuse",
        "details": (("key size", len(key)),),
    }


def detect_key_type(input_file):
    data = Path(input_file).read_bytes()
    if b"-----BEGIN" in data:
        return KEY_TYPE_RSA_PUBKEY

    text = data.decode(errors="ignore")
    hex_text = "".join(re.findall(r"[0-9a-fA-F]", text))
    if len(hex_text) == 64:
        return KEY_TYPE_AES_256

    raise RuntimeError("cannot detect key type, use --type")


def format_hex_array(blob, style, array_name, columns):
    hex_items = ["0x%02x" % b for b in blob]
    lines = []

    for i in range(0, len(hex_items), columns):
        chunk = ", ".join(hex_items[i:i + columns])
        lines.append("    " + chunk)

    if style == "plain":
        return "[\n" + ",\n".join(lines) + "\n]"

    if style == "c":
        return (
            "static const unsigned char %s[] = {\n" % array_name
            + ",\n".join(lines)
            + "\n};\n"
            + "static const unsigned int %s_len = sizeof(%s);" %
              (array_name, array_name)
        )

    raise RuntimeError("unsupported array style %s" % style)


def main():
    parser = argparse.ArgumentParser(
        description="Convert RSA PEM public/private keys and AES-256 text keys to binary or array format")
    parser.add_argument("-i", "--input", required=True,
                        help="input key file")
    parser.add_argument("-o", "--output",
                        help="output binary file; default depends on key type")
    parser.add_argument("--type", choices=("auto", KEY_TYPE_RSA_PUBKEY, KEY_TYPE_AES_256),
                        default="auto", help="input key type")
    parser.add_argument("--no-bin", action="store_true",
                        help="do not write binary output; useful with --dump-array")
    parser.add_argument("--exponent-width", type=int, choices=(1, 2, 3, 4),
                        help="RSA only: pad exponent E to this byte width")
    parser.add_argument("--dump-array", action="store_true",
                        help="print converted data as hex array text for copy/paste")
    parser.add_argument("--array-style", choices=("c", "plain"), default="c",
                        help="array text style for --dump-array")
    parser.add_argument("--array-name",
                        help="array name when --array-style=c")
    parser.add_argument("--array-columns", type=int, default=12,
                        help="hex byte columns per line for --dump-array")
    args = parser.parse_args()

    try:
        if args.array_columns <= 0:
            raise RuntimeError("array-columns must be positive")

        key_type = args.type
        if key_type == "auto":
            key_type = detect_key_type(args.input)

        if key_type == KEY_TYPE_RSA_PUBKEY:
            result = convert_rsa_pubkey(args.input, args.exponent_width)
        elif key_type == KEY_TYPE_AES_256:
            if args.exponent_width:
                raise RuntimeError("--exponent-width is only valid for rsa-pubkey")
            result = convert_aes_256(args.input)
        else:
            raise RuntimeError("unsupported key type %s" % key_type)

        output = args.output or result["default_output"]
        array_name = args.array_name or result["default_array_name"]
        blob = result["blob"]

        if not args.no_bin:
            Path(output).write_bytes(blob)
    except Exception as ex:
        print("error: %s" % ex, file=sys.stderr)
        return 1

    print("input          : %s" % args.input)
    print("type           : %s" % result["type"])
    if not args.no_bin:
        print("output         : %s" % output)
    print("total size     : %d" % len(blob))
    print("layout         : %s" % result["layout"])
    for name, value in result["details"]:
        print("%-14s: %s" % (name, value))

    if args.dump_array:
        print("array style    : %s" % args.array_style)
        print("array name     : %s" % array_name)
        print("array columns  : %d" % args.array_columns)
        print("array output:")
        print(format_hex_array(blob, args.array_style, array_name,
                               args.array_columns))

    return 0


if __name__ == "__main__":
    sys.exit(main())
