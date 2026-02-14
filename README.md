# Inctroduciton

This project was inspired by Linux MTD nandsim module.

It implements a minimal storage stack in user space, including
a virtual NAND device, a simple FTL layer, and an NBD-based block
device interface for Linux.

The project consists of the following components:

- **nandsim**

  A lightweight NAND server that emulates basic NAND operations,
  including page read, page write, and block erase.

  It does not implement bit error injection, bad block simulation,
  or power-loss emulation.

- **ftl**

  A minimal demonstration Flash Translation Layer.

  It provides logical-to-physical mapping but does not include
  wear leveling (WL), ECC, bad block management, or power-loss
  protection mechanisms.

- **Supporting tools** (nand_erase, nand_read, nand_write)

  Utilities for directly accessing and testing the emulated NAND device.

- **nbd_server**

  A user-space server that forwards block requests from /dev/nbd0
  to the FTL layer, allowing the virtual storage device to be accessed
  as a standard Linux block device via Network Block Device (NBD).

This architecture enables the emulated NAND + FTL stack to be exposed
as a regular block device, which can then be formatted and mounted using
standard Linux file systems.

For more details, please refer to my blog post: <https://www.jiawei.site/post/ram_ftl_nbd/>

# Build Instructions

```bash
mkdir build
cd build
cmake ..
make
```

# How to Run?

1. Start the NAND Server

```bash
./nandsim
```

2. Load the NBD Kernel Module

```bash
sudo modprobe nbd nbds_max=1
```

3. Start the Local NBD Server

```bash
sudo ./nbd_server
```

4. Access the Block Device

   You can now access the block device `/dev/nbd0`, The device behaves
   like a standard Linux block device and can be formatted and mounted
   using common file system tools;

   While the system is running, you may also use the following utilities
   to directly access the emulated NAND chip:

   - nand_erase
   - nand_read
   - nand_write

   These tools allow you to inspect and manipulate the virtual NAND
   without stopping the NBD service.
