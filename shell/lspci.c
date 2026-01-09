#include <ctype.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <cedos/file.h>

const char *pci_devfs_path = "/dev/pci";

int hex2int(const char *str)
{
	int res = 0;

	while (isxdigit(*str)) {
		res = (res << 4);

		if (isdigit(*str)) {
			res |= *str - '0';
		} else {
			res |= 10 + tolower(*str) - 'a';
		}

		str++;
	}

	return res;
}

int read_device_prop(char *out, const char *format, ...)
{
	char path[256], content[64];
	int devfd, ret;
	va_list args;

	va_start(args, format);
	vsprintf(path, format, args);
	va_end(args);

	devfd = sc_file_open(path, O_RDONLY);

	if (devfd == -1) {
		return -1;
	}

	sc_file_read(devfd, content, sizeof(content));

	ret = hex2int(content);

	if (out != NULL) {
		char *nl = strchr(content, '\n');

		if (nl != NULL) {
			*nl = '\0';
		}

		strcpy(out, content);
	}

	sc_close(devfd);

	return ret;
}

char *classify_device(int class, int subclass, int progif)
{
	int superclass = (class << 8) | subclass;
	int hyperclass = (superclass << 8) | progif;
	char *ret;

	switch (class) {
		case 0x01:
			ret = "Unspecified Mass Storage Controller";
			break;
		case 0x02:
			ret = "Unspecified Network Controller";
			break;
		case 0x03:
			ret = "Unspecified Display Controller";
			break;
		case 0x04:
			ret = "Unspecified Multimedia Controller";
			break;
		case 0x05:
			ret = "Unspecified Memory Controller";
			break;
		case 0x06:
			ret = "Unspecified Bridge";
			break;
		case 0x07:
			ret = "Unspecified Simple Communication Controller";
			break;
		case 0x08:
			ret = "Unspecified Base System Peripheral";
			break;
		case 0x09:
			ret = "Unspecified Input Device Controller";
			break;
		case 0x0A:
			ret = "Unspecified Docking Station";
			break;
		case 0x0B:
			ret = "Unspecified Processor";
			break;
		case 0x0C:
			ret = "Unspecified Serial Bus Controller";
			break;
		case 0x0D:
			ret = "Unspecified Wireless Controller";
			break;
		case 0x0E:
			ret = "Unspecified Intelligent Controller";
			break;
		case 0x0F:
			ret = "Unspecified Satellite Communication Controller";
			break;
		case 0x10:
			ret = "Unspecified Encryption Controller";
			break;
		case 0x11:
			ret = "Unspecified Signal Processing Controller";
			break;
		case 0x12:
			ret = "Processing Accelerator";
			break;
		case 0x13:
			ret = "Non-Essential Instrumentation";
			break;
		case 0x40:
			ret = "Co-Processor";
			break;
		default:
			ret = NULL;
			break;
	}

	if (ret == NULL) {
		return "Unknown device class";
	}

	switch (superclass) {
		case 0x0100:
			ret = "SCSI Bus Controller";
			break;
		case 0x0101:
			ret = "IDE Controller";
			break;
		case 0x0102:
			ret = "Floppy Disk Controller";
			break;
		case 0x0103:
			ret = "IPI Bus Controller";
			break;
		case 0x0104:
			ret = "RAID Controller";
			break;
		case 0x0105:
			ret = "ATA Controller";
			break;
		case 0x0106:
			ret = "Serial ATA Controller";
			break;
		case 0x0107:
			ret = "Serial Attached SCSI Controller";
			break;
		case 0x0108:
			ret = "Non-Volatile Memory Controller";
			break;
		case 0x0200:
			ret = "Ethernet Controller";
			break;
		case 0x0300:
			ret = "VGA Compatible Display Controller";
			break;
		case 0x0301:
			ret = "XGA Display Controller";
			break;
		case 0x0302:
			ret = "3D-capable Display Controller";
			break;
		case 0x0400:
			ret = "Multimedia Video Controller";
			break;
		case 0x0401:
			ret = "Multimedia Audio Controller";
			break;
		case 0x0402:
			ret = "Computer Telephony Device";
			break;
		case 0x0403:
			ret = "Audio Device";
			break;
		case 0x0500:
			ret = "RAM Controller";
			break;
		case 0x0501:
			ret = "Flash Controller";
			break;
		case 0x0600:
			ret = "Host Bridge";
			break;
		case 0x0601:
			ret = "ISA Bridge";
			break;
		case 0x0602:
			ret = "EISA Bridge";
			break;
		case 0x0603:
			ret = "MCA Bridge";
			break;
		case 0x0604:
		case 0x0609:
			ret = "PCI-to-PCI Bridge";
			break;
		case 0x0605:
			ret = "PCMCIA Bridge";
			break;
		case 0x0606:
			ret = "NuBus Bridge";
			break;
		case 0x0607:
			ret = "CardBus Bridge";
			break;
		case 0x0608:
			ret = "RACEway Bridge";
			break;
		case 0x060A:
			ret = "InfiniBand-to-PCI Host Bridge";
			break;
		case 0x0700:
			ret = "Serial Controller";
			break;
		case 0x0701:
			ret = "Parallel Controller";
			break;
		case 0x0702:
			ret = "Multiport Serial Controller";
			break;
		case 0x0703:
			ret = "Modem";
			break;
		case 0x0704:
			ret = "IEEE 488.1/2 (GBIP) Controller";
			break;
		case 0x0705:
			ret = "Smart Card Controller";
			break;
		case 0x0C03:
			ret = "USB Controller";
			break;
	}

	switch (hyperclass) {
		case 0x010100:
			ret = "IDE Controller (ISA compat only)";
			break;
		case 0x010105:
			ret = "IDE Controller (PCI native only)";
			break;
		case 0x010180:
			ret = "IDE Controller (ISA compat, bus mastering)";
			break;
		case 0x010185:
			ret = "IDE Controller (PCI native, bus mastering)";
			break;
		case 0x010520:
			ret = "ATA Controller (Single DMA)";
			break;
		case 0x010530:
			ret = "ATA Controller (Chained DMA)";
			break;
		case 0x010600:
			ret = "SATA Controller (Vendor-specific IF)";
			break;
		case 0x010601:
			ret = "SATA Controller (AHCI 1.0)";
			break;
		case 0x010602:
			ret = "SATA Controller (Serial Storage Bus)";
			break;
		case 0x010701:
			ret = "Serial Attached SCSI Controller (SAS)";
			break;
		case 0x010702:
			ret = "Serial Attached SCSI Controller (Serial Storage Bus)";
			break;
		case 0x010801:
			ret = "NVMHCI Controller";
			break;
		case 0x010802:
			ret = "NVM Express Controller";
			break;
		case 0x030000:
			ret = "VGA Controller";
			break;
		case 0x030001:
			ret = "8514-Compatible VGA Controller";
			break;
		case 0x060400:
			ret = "PCI-to-PCI Bridge (Normal Decode)";
			break;
		case 0x060401:
			ret = "PCI-to-PCI Bridge (Subtractive Decode)";
			break;
		case 0x060940:
			ret = "PCI-to-PCI Bridge (Semi-Transparent, Primary to CPU)";
			break;
		case 0x060980:
			ret = "PCI-to-PCI Bridge (Semi-Transparent, Secondary to CPU)";
			break;
		case 0x070000:
			ret = "8250-Compatible Serial Controller (Generic XT)";
			break;
		case 0x070001:
			ret = "16450-Compatible Serial Controller";
			break;
		case 0x070002:
			ret = "16550-Compatible Serial Controller";
			break;
		case 0x070003:
			ret = "16650-Compatible Serial Controller";
			break;
		case 0x070004:
			ret = "16750-Compatible Serial Controller";
			break;
		case 0x070005:
			ret = "16850-Compatible Serial Controller";
			break;
		case 0x070006:
			ret = "16950-Compatible Serial Controller";
			break;
		case 0x080000:
			ret = "Generic 8259-Compatible PIC";
			break;
		case 0x080001:
			ret = "ISA-Compatible PIC";
			break;
		case 0x080002:
			ret = "EISA-Compatible PIC";
			break;
		case 0x080010:
			ret = "I/O APIC Interrupt Controller";
			break;
		case 0x080020:
			ret = "I/O(x) APIC Interrupt Controller";
			break;
		case 0x080100:
			ret = "Generic 8237-Compatible DMA Controller";
			break;
		case 0x080101:
			ret = "ISA-Compatible DMA Controller";
			break;
		case 0x080102:
			ret = "EISA-Compatible DMA Controller";
			break;
		case 0x080103:
			ret = "HPET DMA Controller";
			break;
		case 0x080300:
			ret = "Generic RTC Controller";
			break;
		case 0x080301:
			ret = "ISA-Compatible RTC Controller";
			break;
		case 0x0C0300:
			ret = "USB Controller (UHCI)";
			break;
		case 0x0C0310:
			ret = "USB Controller (OHCI)";
			break;
		case 0x0C0320:
			ret = "USB Controller (EHCI)";
			break;
		case 0x0C0330:
			ret = "USB Controller (XHCI)";
			break;
		case 0x0C03FE:
			ret = "USB Device";
			break;
	}

	return ret;
}

int main(char *args)
{
	struct dirent busde, devde;
	int ibus = 0, idev = 0;
	char path[256], vendor[16], device[16];
	int rootfd, busfd;
	int class, subclass, progif;
	int addr, size, bit0, type;
	const char *typestr;

	(void)args;

	rootfd = sc_file_open(pci_devfs_path, O_RDONLY);

	if (rootfd == -1) {
		printf("Directory not found: '%s'\n", pci_devfs_path);
		return -1;
	}

	while (1) {
		int nextbus = dir_next(rootfd, ibus, &busde);

		if (nextbus == -1) { break; }

		if ((busde.flags & F_DIRECTORY) == 0) {
			printf("error: %s/%s is not a directory\n",
					pci_devfs_path, busde.fname);
			return -1;
		}

		idev = 0;

		sprintf(path, "%s/%s", pci_devfs_path, busde.fname);

		busfd = sc_file_open(path, O_RDONLY);

		if (busfd == -1) {
			printf("Could not open %s.\n", path);
			return -1;
		}

		while (1) {
			int nextdev = dir_next(busfd, idev, &devde);
			char *dtype = NULL;
			const char *dev_fmt = "%s/%s/%s/%s",
				  *bar_fmt = "%s/%s/%s/bar%i/%s";

			if (nextdev == -1) { break; }

			class = read_device_prop(NULL, dev_fmt, pci_devfs_path, busde.fname, devde.fname, "class");
			subclass = read_device_prop(NULL, dev_fmt, pci_devfs_path, busde.fname, devde.fname, "subclass");
			progif = read_device_prop(NULL, dev_fmt, pci_devfs_path, busde.fname, devde.fname, "progif");
			(void)read_device_prop(device, dev_fmt, pci_devfs_path, busde.fname, devde.fname, "device");
			(void)read_device_prop(vendor, dev_fmt, pci_devfs_path, busde.fname, devde.fname, "vendor");

			dtype = classify_device(class, subclass, progif);

			printf("[%s:%s] %s:%s - %s (%x, %x, %x)\n",
					busde.fname, devde.fname, vendor, device,
					dtype, class, subclass, progif);

			for (int bar = 0; bar < 6; bar++) {
				addr = read_device_prop(NULL, bar_fmt, pci_devfs_path, busde.fname, devde.fname, bar, "addr");

				if (addr == -1) {
					continue;
				}

				size = read_device_prop(NULL, bar_fmt, pci_devfs_path, busde.fname, devde.fname, bar, "size");
				bit0 = read_device_prop(NULL, bar_fmt, pci_devfs_path, busde.fname, devde.fname, bar, "bit0");
				type = read_device_prop(NULL, bar_fmt, pci_devfs_path, busde.fname, devde.fname, bar, "type");

				if (bit0 == 1) {
					typestr = "I/O space";
				} else if (bit0 == 0 && type == 0) {
					typestr = "32-bit memory space";
				} else if (bit0 == 0 && type == 1) {
					typestr = "16-bit memory space";
				} else if (bit0 == 0 && type == 2) {
					typestr = "64-bit memory space";
				} else {
					typestr = "INVALID";
				}

				printf("  [BAR %i] addr: %p, size: %p (%s)\n", bar, addr, size, typestr);
			}

			idev = nextdev;
		}

		sc_close(busfd);

		ibus = nextbus;
	}

	return 0;
}
