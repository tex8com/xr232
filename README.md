# xr232 — True Random Entropy File Generator

A C utility for the **Raspberry Pi** (and other Linux systems) that collects hardware entropy from the **XR232USB True Random Number Generator** and writes it to a binary file.

The generated entropy files can be used as key material for the companion **[one-time-pad](https://github.com/tex8com/one-time-pad)** encryption tool.

---

## What is the XR232USB?

The [XR232USB](http://jtxp.org/tech/xr232usb_en.htm) is a hardware True Random Number Generator (TRNG) that produces genuinely random bytes based on physical noise — not a mathematical algorithm. This matters because One-Time Pad encryption is only unbreakable if the key material is **truly random**, not pseudo-random.

The XR232USB connects via USB and appears as a serial device (`/dev/ttyUSB0`).

---

## Build

```bash
gcc -o xr232 xr232_pi.c
```

No external dependencies. Standard C + POSIX serial port API.

---

## Usage

```bash
./xr232 <size_in_mb>
```

**Example — generate 1 GB of entropy:**
```bash
./xr232 1024
```

Output is written to `raw_entropy_file.entr` in the current directory.

```
Device found!
Starting entropy collection (1024 MB target)...
collected: 1 MB
collected: 2 MB
...
Done! 1024 MB written to raw_entropy_file.entr
```

---

## Full Workflow with One-Time Pad

```bash
# Step 1: Generate true random key material (1 GB)
./xr232 1024

# Step 2: Create an OTP key pair from the entropy file
otp -s 3 raw_entropy_file.entr MyKey_2025

# Step 3: Encrypt a message
otp -v secret.txt MyKey_2025_1024MB_VVV.zfz secret.otp

# Step 4: Recipient decrypts
otp -e secret.otp MyKey_2025_1024MB_EEE.zfz secret_decrypted.txt
```

---

## Hardware Setup

| Component | Details |
|-----------|---------|
| TRNG | XR232USB |
| Interface | USB → `/dev/ttyUSB0` |
| Baud rate | 57600 |
| Data format | 8N1 with RTS/CTS hardware flow control |

The device must be present at `/dev/ttyUSB0` before running. If your system assigns a different path (e.g. `/dev/ttyUSB1`), adjust the `open()` call in `xr232_pi.c` accordingly.

You may need to add your user to the `dialout` group to access the serial port:
```bash
sudo usermod -aG dialout $USER
```

---

## Security Notes

- **Never use pseudo-random sources** as key material for OTP encryption. The security guarantee only holds for truly random keys.
- Store the generated `.entr` file on an **air-gapped computer** — never expose it to a network-connected machine.
- After converting the entropy file into OTP key files, securely delete the raw `.entr` file (`shred -u raw_entropy_file.entr` on Linux).

---

## Companion Tool

**[one-time-pad](https://github.com/tex8com/one-time-pad)** — converts the entropy file into usable OTP key pairs and performs encryption/decryption.

---

## License

GPL-2.0 — see [LICENSE](LICENSE)
