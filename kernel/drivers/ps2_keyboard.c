#include "drivers/keyboard.h"
#include "interrupts.h"
#include "pic.h"
#include "core.h"
#include "sched/sched.h"
#include "common/memory.h"
#include "common/assembly.h"
#include "devfs.h"

#define PS2_DATA				0x60
#define PS2_COMMAND				0x64

#define PS2_READ_CONF           0x20
#define PS2_WRTE_CONF           0x60

#define PS2_DISABLE_A           0xAD
#define PS2_DISABLE_B			0xA7

#define PS2_ENABLE_A            0xAE
#define PS2_ENABLE_B            0xA8

#define PS2_SUCCESS             0xFA
#define PS2_FAILURE             0xFC

#define PS2_PORTA_IE            (1 << 0)
#define PS2_PORTB_IE            (1 << 1)

#define PS2_OUTBUF_AVAIL        (1 << 0)
#define PS2_INBUF_AVAIL         (1 << 1)

#define PS2_PORTA_PIC_INT_NO    (1)
#define PS2_PORTB_PIC_INT_NO    (12)

/* bits 3 and 7 in the configuration byte must be 0 */
#define PS2_CONFIG_MASK         ~((1 << 3) | (1 << 7))

#define BUFFER_LENGTH           (128)

#ifdef DEBUG
#define PRINT_DBG(...) printk("[" __FILE__ "] " __VA_ARGS__)
#else
#define PRINT_DBG(...) {}
#endif

/*!
 * Initializes the PS/2 keyboard.
 * \return 1 on success, 0 on fail
 */
int ps2_kb_init(void);

/*!
 * Reads a single character from the PS/2 keyboard
 * \return A single char corresponding to a key press.
 */
int ps2_kb_readc(void);

//! PS/2 keyboard driver (default driver)
KB_DRIVER ps2_kb = {
    "PS/2 keyboard driver",
    ps2_kb_init,
    ps2_kb_readc
};

static struct devfs_file *tty_ps2_open(struct devfs_device *);
static ssize_t tty_ps2_read(struct devfs_file *, void *, size_t);

static struct devfs_ops tty_ps2_devfs_ops = {
	.open = tty_ps2_open,
	.read = tty_ps2_read,
};

static struct devfs_device tty_ps2_devfs = DEVFS_DEVICE("tty-ps2", &tty_ps2_devfs_ops);

uint8_t *buffer;
volatile uint32_t buffer_head, buffer_tail;

__attribute__((always_inline)) inline void buffer_enqueue(uint8_t value) {
    buffer[buffer_head] = value;
    buffer_head = (buffer_head + 1) % BUFFER_LENGTH;
    if (buffer_head == buffer_tail) {
        buffer_tail = (buffer_tail + 1) % BUFFER_LENGTH;
    }
}

__attribute__((always_inline)) inline uint8_t buffer_dequeue(void) {
    uint8_t res = buffer[buffer_tail];
    buffer_tail = (buffer_tail + 1) % BUFFER_LENGTH;
    return res;
}

__attribute__((always_inline)) inline int buffer_empty(void) {
    return (buffer_head == buffer_tail);
}

__attribute__((interrupt)) void keyboard_int_handler(INTERRUPT_FRAME *frame) {
	(void)frame;
	while (inb(PS2_COMMAND) & PS2_OUTBUF_AVAIL) {
		nop(); nop(); nop(); nop();
		buffer_enqueue(inb(PS2_DATA));
		nop(); nop(); nop(); nop();
	}

	pic1_eoi();
}

__attribute__((interrupt)) void mouse_int_handler(INTERRUPT_FRAME *frame) {
	(void)frame;
	while (inb(PS2_COMMAND) & PS2_OUTBUF_AVAIL) {
		nop(); nop(); nop(); nop();
		(void)inb(PS2_DATA);
		nop(); nop(); nop(); nop();
	}

	pic2_eoi();
}

int ps2_kb_init(void) {
	buffer_head = 0;
	buffer_tail = 0;

	buffer = malloc(BUFFER_LENGTH);

	// clear incoming data
	inb(PS2_DATA);

	nop(); nop(); nop(); nop();

	// get keyboard configuration
	outb(PS2_READ_CONF, PS2_COMMAND);
	nop(); nop(); nop(); nop();
	uint8_t conf = inb(PS2_DATA);

	// set keyboard configuration
	conf |= PS2_PORTA_IE | PS2_PORTB_IE;
	conf &= PS2_CONFIG_MASK;

	outb(PS2_WRTE_CONF, PS2_COMMAND);
	nop(); nop(); nop(); nop();
	outb(conf, PS2_DATA);

	install_interrupt(PIC1_IRQ(0x01), keyboard_int_handler, 0x18, INT_GATE);
	install_interrupt(PIC2_IRQ(0x04), mouse_int_handler, 0x18, INT_GATE);

	pic_unmask_interrupt(PS2_PORTA_PIC_INT_NO);
	pic_unmask_interrupt(PS2_PORTB_PIC_INT_NO);

	devfs_register_device(&tty_ps2_devfs, NULL);

	return 1;
}

int ps2_kb_readc(void) {
    if (buffer_empty()) {
        return -1;
    } else {
        return (int)(buffer_dequeue());
    }
}

static struct devfs_file *tty_ps2_open(struct devfs_device *device)
{
	(void)device;

	return malloc(sizeof(struct devfs_file));
}

static ssize_t tty_ps2_read(struct devfs_file *file, void *buffer, size_t size) {
	size_t i = 0;
	static int state = 0;
	static char next[2];
	char *cbuf = buffer;

	(void)file;

	while (i < size) {
		if (state > 0) {
			cbuf[i++] = next[--state];
			continue;
		}
		char table[] = {
			'^', 0x1B, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '\\', '`', 0x08,
			'\t', 'q', 'w', 'e', 'r', 't', 'z', 'u', 'i', 'o', 'p', '?', '+', '\n',
			0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', '/', '?', '#',
			0, '<', 'y', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '-', 0, 0, 0, ' ',
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'A' };
		int scancode = ps2_kb_readc();
		if (scancode < 0) {
			break;
		} else if (scancode <= 60) {
			char c = scancode <= 60 ? table[scancode] : 0;
			if (c == 0) { continue; }
			cbuf[i++] = c;
		} else if (scancode == 0xE0) {
			scancode = ps2_kb_readc();
			if (scancode > 0x48 || table[scancode] == 0) { continue; }
			cbuf[i++] = '^';
			next[1] = '[';
			next[0] = table[scancode];
			state = 2;
		}
	}

	return (ssize_t)i;
}

