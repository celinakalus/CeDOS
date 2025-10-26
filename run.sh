#!/usr/bin/env sh

QEMU_EXE="$(which qemu-system-i386)"
QEMU_ARGS=""

LOGS_DIR=${LOGS_DIR:-${PWD}/logs}

print_help()
{
	cat << EOF
Usage: $0 <path> [nvh]...
  <path>    Specify CeDOS image to be booted
  -n        Start QEMU without VGA graphics"
  -v        Enable VNC on port 5900"

Image can be specified using <path> or environment variable CEDOS_IMAGE. If no
image file is specified, the file 'images/cedos.img' relative to the script will
be booted, assuming the script is inside the build tree.
EOF
}

while getopts nvhg opt; do
	case $opt in
		n) QEMU_NOGRAPHIC="1" ;;
		v) QEMU_VNC="1" ;;
		g) QEMU_GDB="1" ;;
		h) print_help ;;
	esac
done

shift $(($OPTIND -1))

if [ ! -z "${1}" ]; then
	CEDOS_IMAGE="${1}"
fi

if [ -z "${CEDOS_IMAGE}" ]; then
	# default to path relative to script
	CEDOS_IMAGE="$(dirname "$(realpath "${0}")")/images/cedos.img"
fi

if [ -f "${CEDOS_IMAGE}" ]; then
	echo "Using image file ${CEDOS_IMAGE}."
else
	echo "CeDOS image file not found: ${CEDOS_IMAGE}. Try -h for help."
	exit -1
fi

echo "Writing logs to ${LOGS_DIR}."

mkdir -p "${LOGS_DIR}"

QEMU_ARGS="${QEMU_ARGS} -drive index=0,if=floppy,format=raw,file=${CEDOS_IMAGE}"
QEMU_ARGS="${QEMU_ARGS} -m 64 -serial file:${LOGS_DIR}/serial.log"
QEMU_ARGS="${QEMU_ARGS} -serial telnet:localhost:4444,server,nowait"
QEMU_ARGS="${QEMU_ARGS} -monitor stdio -no-reboot"
QEMU_ARGS="${QEMU_ARGS} -d int,cpu_reset,exec,in_asm"

if [ ! -z "${QEMU_GDB}" ]; then
	QEMU_ARGS="${QEMU_ARGS} -s -S"
fi

if [ ! -z "${QEMU_VNC}" ]; then
	QEMU_ARGS="${QEMU_ARGS} -vnc :0"
fi

if [ -z "${QEMU_NOGRAPHIC}" ]; then
	QEMU_ARGS="${QEMU_ARGS} -vga std"
else
	QEMU_ARGS="${QEMU_ARGS} -nographic"
fi

if ! touch "${CEDOS_IMAGE}" 2>/dev/null; then
	echo "CeDOS image is not editable; Running QEMU in snapshot mode."
	echo "All changes to the image during execution WILL BE LOST."
	QEMU_ARGS="${QEMU_ARGS} -snapshot"
fi

"${QEMU_EXE}" ${QEMU_ARGS} 2> "${LOGS_DIR}/run_err.log"
