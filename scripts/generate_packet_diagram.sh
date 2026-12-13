#!/bin/bash

if ! command -v pktfmt >/dev/null 2>&1; then
    printf 'Error: pktfmt is not installed. Install it with: pip install pktfmt\n' >&2
    exit 1
fi

function format_packet() {
    echo '```'
    pktfmt "$1"
    echo '```'
    printf "\n"
}

format_packet \
"Magic=0x67:8,
Version:8,
Op=(REPL_)GET:8,
Request ID (UUIDv4):128,
Key length:16,
Key:*,
"

format_packet \
"Magic=0x67:8,
Version:8,
Op=(REPL_)PUT:8,
Request ID (UUIDv4):128,
Timestamp:64,
Key length:16,
Key:*,
Value length:16,
Value:*
"

format_packet \
"Magic=0x67:8,
Version:8,
Op=(REPL_)DEL:8,
Request ID (UUIDv4):128,
Timestamp:64,
Key length:16,
Key:*,
"

format_packet \
"Magic=0x67:8,
Version:8,
Op=RET:8,
Status:8,
Request ID (UUIDv4):128,
Value length:16,
Value:*
"

format_packet \
"Magic=0x67:8,
Version:8,
Op=REPL_ACK:8,
Status:8,
Request ID (UUIDv4):128,
Write ID (UUIDv4):128,
Timestamp:64,
Value length:16,
Value:*
"

