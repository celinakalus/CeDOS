#include <stdint.h>

#include <common/bitfield.h>

typedef uint8_t bf_internal_t;
const size_t shift = 3;

/**
 * Get the value of a single bit of a bitfield.
 *
 * @param bf Pointer to the bitfield
 * @param size Size of the bitfield in chars
 * @param i Index of the bit to get
 *
 * @return Value of the bit at index @p i, or 0 if out of bounds.
 */
int bitfield_get(bitfield_t *bf, size_t size, int i)
{
	size_t byte_i = i >> shift;
	int bit_i = (unsigned int)(i) & ((1u << shift) - 1);
	bf_internal_t *table = bf;

	if (sizeof(bf_internal_t) * byte_i >= size) {
		return 0;
	}

	return (table[byte_i] >> bit_i) & 1;
}

/**
 * Set the value of a single bit of a bitfield.
 *
 * @param bf Pointer to the bitfield
 * @param size Size of the bitfield in chars
 * @param i Index of the bit to set
 * @param value 0 if the bit should be cleared, or any other value if it should
 * be set.
 *
 * @return 0 if setting was successful, any non-zero value if @p i was out of
 * bounds.
 */
int bitfield_set(bitfield_t *bf, size_t size, int i, int value)
{
	size_t byte_i = i >> shift;
	int bit_i = (unsigned int)(i) & ((1u << shift) - 1);
	bf_internal_t *table = bf;

	if (sizeof(bf_internal_t) * byte_i >= size) {
		return i;
	}

	if (value != 0) {
		table[byte_i] |=   1 << bit_i;
	} else {
		table[byte_i] &= ~(1 << bit_i);
	}

	return 0;
}
