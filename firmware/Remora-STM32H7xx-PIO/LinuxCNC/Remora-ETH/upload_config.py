#!/usr/bin/env python3
"""Validate and upload Remora config.txt to STM32H7 + W5500 over TFTP (UDP/69, RFC 1350)."""

import binascii
import json
import math
import socket
import struct
import sys


TFTP_OP_DATA = 3
TFTP_OP_ACK = 4
TFTP_OP_ERROR = 5
TFTP_OP_WRQ = 2
TFTP_BLOCK_SIZE = 512


def _wait_ack(sock, expected_block, expected_peer=None):
    """Wait for TFTP ACK matching expected_block; returns sender (ip, port)."""
    while True:
        pkt, addr = sock.recvfrom(516)
        if expected_peer is not None and addr != expected_peer:
            continue
        if len(pkt) < 4:
            continue
        opcode, arg = struct.unpack("!HH", pkt[:4])
        if opcode == TFTP_OP_ERROR:
            msg = pkt[4:].split(b"\x00", 1)[0].decode("ascii", errors="replace")
            raise RuntimeError(f"Erreur TFTP serveur (code {arg}): {msg}")
        if opcode == TFTP_OP_ACK and arg == (expected_block & 0xFFFF):
            return addr


def tftp_upload_bytes(host, port, remote_name, data, timeout=5.0, retries=5):
    """Upload raw bytes to a RFC 1350 TFTP server using Python standard library only."""
    wrq = struct.pack("!H", TFTP_OP_WRQ) + remote_name.encode("ascii") + b"\x00octet\x00"

    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.settimeout(timeout)

        peer = None
        for attempt in range(1, retries + 1):
            sock.sendto(wrq, (host, port))
            try:
                peer = _wait_ack(sock, 0)
                break
            except socket.timeout:
                if attempt == retries:
                    raise TimeoutError(
                        f"Aucune reponse TFTP (WRQ/ACK0) depuis {host}:{port} apres {retries} essais."
                    )

        blocks = [data[i:i + TFTP_BLOCK_SIZE] for i in range(0, len(data), TFTP_BLOCK_SIZE)]
        if len(data) % TFTP_BLOCK_SIZE == 0:
            blocks.append(b"")

        for idx, chunk in enumerate(blocks, start=1):
            blk = idx & 0xFFFF
            pkt = struct.pack("!HH", TFTP_OP_DATA, blk) + chunk
            for attempt in range(1, retries + 1):
                sock.sendto(pkt, peer)
                try:
                    _wait_ack(sock, blk, expected_peer=peer)
                    break
                except socket.timeout:
                    if attempt == retries:
                        raise TimeoutError(
                            f"Timeout TFTP au bloc {idx}/{len(blocks)} vers {peer[0]}:{peer[1]}."
                        )


def main():
    if len(sys.argv) < 2:
        print(f"Usage: {sys.argv[0]} <config.txt> [ip_carte (defaut 10.10.10.10)] [port (defaut 69)]")
        sys.exit(1)

    config_path = sys.argv[1]
    target_ip = sys.argv[2] if len(sys.argv) >= 3 else "10.10.10.10"
    target_port = int(sys.argv[3]) if len(sys.argv) >= 4 else 69

    with open(config_path, "r", encoding="utf-8") as json_file:
        try:
            json.load(json_file)
            print("JSON valide, preparation de l'envoi TFTP...")
        except ValueError as exc:
            print(f"ERREUR: fichier JSON invalide : {exc}")
            sys.exit(1)

    with open(config_path, "rb") as f:
        config = f.read()

    json_length = len(config)
    length_words = math.ceil(json_length / 4)
    mod = json_length % 4
    print(f"Taille JSON (octets) = {json_length}, (mots 32-bit) = {length_words}, modulo = {mod}")

    if mod > 0:
        config += bytes(4 - mod)

    crc32 = binascii.crc32(config) & 0xFFFFFFFF
    print(f"CRC-32 = 0x{crc32:08X}")

    metadata = bytearray(512)
    metadata[0:4] = crc32.to_bytes(4, "little")
    metadata[4:8] = length_words.to_bytes(4, "little")
    metadata[8:12] = json_length.to_bytes(4, "little")

    payload = bytes(metadata) + config

    print(f"Envoi TFTP vers {target_ip}:{target_port} ({len(payload)} octets) ...")
    tftp_upload_bytes(target_ip, target_port, "config", payload, timeout=5.0, retries=5)
    print("Upload termine ! Verifiez le port serie / redemarrez si necessaire.")


if __name__ == "__main__":
    main()
