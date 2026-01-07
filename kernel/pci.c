#include <stddef.h>
#include <stdint.h>

#include <common/assembly.h>
#include <common/list.h>
#include <common/memory.h>

#include "core.h"
#include "devfs.h"

#define PCI_NUM_BUSSES (256)
#define PCI_NUM_DEVICES (32)
#define PCI_NUM_FUNCTIONS (8)

#define IO_CONFIG_ADDR (0xCF8)
#define IO_CONFIG_DATA (0xCFC)

#define CONFIG_ADDR_ENABLE (31)
#define CONFIG_ADDR_BUS (16)
#define CONFIG_ADDR_PORT (11)
#define CONFIG_ADDR_FUNC (8)
#define CONFIG_ADDR_REG (0)

#define VENDOR_DEVICE_ID_REGISTER (0x00)

#define VENDOR_ID_BIT_MASK (0x0000FFFF)
#define VENDOR_ID_BIT_SHIFT (0)

#define VENDOR_ID_INVALID (0xFFFF)

#define DEVICE_ID_BIT_MASK (0xFFFF0000)
#define DEVICE_ID_BIT_SHIFT (16)

#define CLASS_CODE_REGISTER (0x08)

#define CLASS_CODE_BIT_MASK (0xFF000000)
#define CLASS_CODE_BIT_SHIFT (24)

#define SUBCLASS_CODE_BIT_MASK (0x00FF0000)
#define SUBCLASS_CODE_BIT_SHIFT (16)

#define HEADER_TYPE_REGISTER (0x0C)

#define HEADER_TYPE_BIT_MASK (0x00FF0000)
#define HEADER_TYPE_BIT_SHIFT (16)

#define HEADER_TYPE_STANDARD (0x00)
#define HEADER_TYPE_PCI_BRIDGE (0x01)
#define HEADER_TYPE_CARDBUS_BRIDGE (0x02)

#define BRIDGE_SECONDARY_BUS_REGISTER (0x18)
#define BRIDGE_SECONDARY_BUS_MASK (0x0000FF00)
#define BRIDGE_SECONDARY_BUS_SHIFT (8)

#define BAR_REGISTER(i) (0x10 + 4 * (i))
#define NUM_BARS (6)

#define BAR_MEM_SPACE_MASK (~0x0000000F)
#define BAR_IO_SPACE_MASK (~0x00000003)

#define DEVFS_STR_SHORT (4)
#define DEVFS_STR_LONG (6)

struct pci_bus;

struct pci_bar {
	uint32_t addr;

	struct devfs_device devfs;
};

struct pci_device {
	uint16_t vendor_id;
	uint16_t device_id;

	int port;
	int function;

	uint8_t class_code;
	uint8_t subclass_code;

	uint8_t header_type;

	char vendor_str[DEVFS_STR_LONG];
	char device_str[DEVFS_STR_LONG];

	char class_str[DEVFS_STR_SHORT];
	char subclass_str[DEVFS_STR_SHORT];
	char header_str[DEVFS_STR_SHORT];

	struct pci_bar bar[NUM_BARS];

	struct pci_bus *bus;

	struct list_node node;

	struct devfs_node devfs;

	struct devfs_static_device devfs_vendor;
	struct devfs_static_device devfs_device;

	struct devfs_static_device devfs_class;
	struct devfs_static_device devfs_subclass;
	struct devfs_static_device devfs_header;
};

struct pci_bus {
	uint8_t index;

	struct pci_device *bridge;

	struct list_node node;

	struct devfs_node devfs;
};

struct pci {
	struct list devices;
	struct list busses;

	struct devfs_node devfs;
} pci = {
	.devices = LIST_INIT(),
	.busses = LIST_INIT(),

	.devfs = {
		.name = "pci",
	},
};

static int pci_read_register(struct pci_device *dev, uint8_t reg, uint32_t *res)
{
	uint32_t config_addr = 0;

	config_addr |= (1U << CONFIG_ADDR_ENABLE);
	config_addr |= (uint32_t)(dev->bus->index) << CONFIG_ADDR_BUS;
	config_addr |= (uint32_t)(dev->port) << CONFIG_ADDR_PORT;
	config_addr |= (uint32_t)(dev->function) << CONFIG_ADDR_FUNC;
	config_addr |= (uint32_t)(reg) << CONFIG_ADDR_REG;

	outl(config_addr, IO_CONFIG_ADDR);

	*res = inl(IO_CONFIG_DATA);

	return 0;
}

/*
static int pci_write_register(struct pci_device *dev, uint8_t reg, uint32_t val)
{
	uint32_t config_addr = 0;

	config_addr |= (1U << CONFIG_ADDR_ENABLE);
	config_addr |= (uint32_t)(dev->bus->index) << CONFIG_ADDR_BUS;
	config_addr |= (uint32_t)(dev->port) << CONFIG_ADDR_PORT;
	config_addr |= (uint32_t)(dev->function) << CONFIG_ADDR_FUNC;
	config_addr |= (uint32_t)(reg) << CONFIG_ADDR_REG;

	outl(config_addr, IO_CONFIG_ADDR);
	outl(val, IO_CONFIG_DATA);

	return 0;
}
*/

static char *pci_hexchr(char *outbuf, int value)
{
	static const char *hex = "0123456789abcdef";

	outbuf[0] = hex[(value >> 4) & 0x0F];
	outbuf[1] = hex[(value >> 0) & 0x0F];

	return &outbuf[2];
}

static void pci_hexstr_u8(char *outbuf, int value)
{
	outbuf = pci_hexchr(outbuf, value);
	*(outbuf++) = '\0';
}

static void pci_hexstr_u8n(char *outbuf, int value)
{
	outbuf = pci_hexchr(outbuf, value);
	*(outbuf++) = '\n';
	*(outbuf++) = '\0';
}

static void pci_hexstr_u16(char *outbuf, int value)
{
	outbuf = pci_hexchr(outbuf, value >> 8);
	outbuf = pci_hexchr(outbuf, value);
	*(outbuf++) = '\0';
}

static void pci_hexstr_u16n(char *outbuf, int value)
{
	outbuf = pci_hexchr(outbuf, value >> 8);
	outbuf = pci_hexchr(outbuf, value);
	*(outbuf++) = '\n';
	*(outbuf++) = '\0';
}

static struct pci_bus *pci_register_bus(int bus, struct pci_device *bridge)
{
	struct pci_bus *bus_p;

	bus_p = malloc(sizeof(struct pci_bus));

	if (bus_p == NULL) {
		return NULL;
	}

	bus_p->index = bus;
	bus_p->bridge = bridge;

	list_append(&pci.busses, &(bus_p->node));

	return bus_p;
}
static struct pci_device *pci_register_device(int port, int func, struct pci_bus *bus)
{
	struct pci_device *dev_p;
	uint32_t reg_value;

	struct pci_device dev = {
		.bus = bus,
		.port = port,
		.function = func,
	};

	pci_read_register(&dev, VENDOR_DEVICE_ID_REGISTER, &reg_value);

	uint16_t vendor_id =
		(reg_value & VENDOR_ID_BIT_MASK) >> VENDOR_ID_BIT_SHIFT;
	uint16_t device_id =
		(reg_value & DEVICE_ID_BIT_MASK) >> DEVICE_ID_BIT_SHIFT;

	if (vendor_id == VENDOR_ID_INVALID) {
		return NULL;
	}

	dev_p = malloc(sizeof(struct pci_device));

	if (dev_p == NULL) {
		return NULL;
	}

	dev_p->port = port;
	dev_p->function = func;
	dev_p->bus = bus;

	dev_p->vendor_id = vendor_id;
	dev_p->device_id = device_id;

	pci_read_register(dev_p, CLASS_CODE_REGISTER, &reg_value);

	dev_p->class_code =
		(reg_value & CLASS_CODE_BIT_MASK) >> CLASS_CODE_BIT_SHIFT;
	dev_p->subclass_code =
		(reg_value & SUBCLASS_CODE_BIT_MASK) >> SUBCLASS_CODE_BIT_SHIFT;

	pci_read_register(dev_p, HEADER_TYPE_REGISTER, &reg_value);

	dev_p->header_type =
		(reg_value & HEADER_TYPE_BIT_MASK) >> HEADER_TYPE_BIT_SHIFT;

	if (dev_p->header_type == HEADER_TYPE_STANDARD) {
		for (int i = 0; i < NUM_BARS; i++) {
			pci_read_register(dev_p, BAR_REGISTER(i), &(dev_p->bar[i].addr));
		}
	}

	list_append(&pci.devices, &(dev_p->node));

	return dev_p;
}

int pci_init(void)
{
	int num_devices = 0;
	int func;
	uint32_t reg_value;
	struct pci_bus *bus_p;
	struct pci_device *dev_p;

	devfs_create_node(&(pci.devfs), NULL);

	/* register Host-to-PCI-bridge(s) */
	for (func = 0; func < PCI_NUM_FUNCTIONS; func++) {
		struct pci_bus b0 = {
			.index = 0,
		};

		struct pci_device d0 = {
			.bus = &b0,
			.port = 0,
			.function = func,
		};

		reg_value = 0;
		pci_read_register(&d0, VENDOR_DEVICE_ID_REGISTER, &reg_value);

		uint16_t vendor_id =
			(reg_value & VENDOR_ID_BIT_MASK) >> VENDOR_ID_BIT_SHIFT;

		if (vendor_id == VENDOR_ID_INVALID) {
			continue;
		}

		bus_p = pci_register_bus(func, NULL);
	}

	/* register subdevices and assign bus numbers to bridges */
	LIST_FOR_EACH_ENTRY(&(pci.busses), struct pci_bus, node, bus_p) {
		for (int port = 0; port < PCI_NUM_DEVICES; port++) {
			for (func = 0; func < PCI_NUM_FUNCTIONS; func++) {
				dev_p = pci_register_device(port, func, bus_p);

				if (dev_p == NULL) {
					continue;
				}

				if ((dev_p->header_type & HEADER_TYPE_PCI_BRIDGE) != 0) {
					pci_read_register(dev_p, BRIDGE_SECONDARY_BUS_REGISTER,
							&reg_value);

					int ibus = (reg_value & BRIDGE_SECONDARY_BUS_MASK)
						>> BRIDGE_SECONDARY_BUS_SHIFT;

					(void)pci_register_bus(ibus, dev_p);
				}

				num_devices++;
			}
		}
	}

	/* populate the devfs */
	LIST_FOR_EACH_ENTRY(&(pci.busses), struct pci_bus, node, bus_p) {
		pci_hexstr_u8(bus_p->devfs.name, bus_p->index);
		devfs_create_node(&(bus_p->devfs), &(pci.devfs));
	}

	LIST_FOR_EACH_ENTRY(&(pci.devices), struct pci_device, node, dev_p) {
		pci_hexstr_u16(dev_p->devfs.name, (dev_p->port << 8) | dev_p->function);
		dev_p->devfs.name[2] = '.';

		pci_hexstr_u8n(dev_p->class_str, dev_p->class_code);
		pci_hexstr_u8n(dev_p->subclass_str, dev_p->subclass_code);
		pci_hexstr_u8n(dev_p->header_str, dev_p->header_type);

		pci_hexstr_u16n(dev_p->device_str, dev_p->device_id);
		pci_hexstr_u16n(dev_p->vendor_str, dev_p->vendor_id);

		dev_p->devfs_class
			= DEVFS_STATIC_DEVICE("class", dev_p->class_str);
		dev_p->devfs_subclass
			= DEVFS_STATIC_DEVICE("subclass", dev_p->subclass_str);
		dev_p->devfs_header
			= DEVFS_STATIC_DEVICE("header", dev_p->header_str);

		dev_p->devfs_device
			= DEVFS_STATIC_DEVICE("device", dev_p->device_str);
		dev_p->devfs_vendor
			= DEVFS_STATIC_DEVICE("vendor", dev_p->vendor_str);

		devfs_create_node(&(dev_p->devfs), &(dev_p->bus->devfs));

		devfs_register_device(&(dev_p->devfs_class.device), &(dev_p->devfs));
		devfs_register_device(&(dev_p->devfs_subclass.device), &(dev_p->devfs));
		devfs_register_device(&(dev_p->devfs_header.device), &(dev_p->devfs));

		devfs_register_device(&(dev_p->devfs_device.device), &(dev_p->devfs));
		devfs_register_device(&(dev_p->devfs_vendor.device), &(dev_p->devfs));
	}

	printk("\nfound %i PCI devices:\n", num_devices);

	struct pci_device *entry;
	LIST_FOR_EACH_ENTRY(&pci.devices, struct pci_device, node, entry) {
		printk(
				"- bus:         %x\n"
				"  port:        %x\n"
				"  vendor id:   %x\n"
				"  device id:   %x\n"
				"  class:       %x\n"
				"  subclass:    %x\n"
				"  header type: %x\n",
				entry->bus->index, entry->port,
				entry->vendor_id, entry->device_id,
				entry->class_code, entry->subclass_code,
				entry->header_type);
		if (entry->header_type == HEADER_TYPE_STANDARD) {
			for (int i = 0; i < NUM_BARS; i++) {
				printk("  - BAR %i:   %x\n", i, entry->bar[i].addr);
			}
		}
	}

	return 0;
}
