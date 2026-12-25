# SPDX-License-Identifier: GPL-3.0-only
"""Install the Elite app-only loader staging path into the pinned OTA source."""
def loader_header(ota):
    body = ota[32:]
    crc = int.from_bytes(ota[2:4], "little")
    rows = [", ".join(f"0x{byte:02x}" for byte in body[i:i + 16]) for i in range(0, len(body), 16)]
    return (f"#define ELITE_LOADER_CRC 0x{crc:04x}u\n"
            "static const uint8_t elite_loader_body[] = {\n    " + ",\n    ".join(rows) + "\n};\n")


def stage(source):
    """A package with this build's own loader takes the byte-checked path. M-VAVE's loader is staged as the pinned
    source does it. On an FM-1 so is another firmware's loader (Big Beat's), so Telegram can be replaced by a
    normal update; its flash image must have the FM-1's size, which refuses a package made for an SMK-37.
    An SMK-37 still takes only its own loader and M-VAVE's."""
    anchor = "static int ota_stage(void)"
    begin = "    ota_touched = 1;\n    for (i = 0; i < OTA_AREA_LEN;"
    end = "    /* 6. the host confirms: nothing is committed without it */"
    request = "        if (ota_send_msg(0x30, q, 8))"
    reply = "                for (i = 0; i < len; i++)"
    for marker in (anchor, begin, end, request, reply):
        if source.count(marker) != 1:
            raise ValueError("Unexpected retained OTA staging source")
    source = source.replace(request, "        ota_trace(ELITE_OTA_REQUEST, addr);\n" + request)
    source = source.replace(reply, "                ota_trace(ELITE_OTA_REPLY, addr);\n" + reply)
    source = source.replace(anchor, '#include "board/ota_safe_stage.inc"\n\n' + anchor)
    start, stop = source.index(begin), source.index(end)
    if stop <= start:
        raise ValueError("Unexpected retained OTA staging boundaries")
    official = "".join("    " + line for line in source[start:stop].splitlines(keepends=True))
    return source[:start] + """    unsigned foreign = 0;
#ifdef BOARD_FM1
    foreign = own && !official && (len != sizeof elite_loader_body || c != ELITE_LOADER_CRC);
    if (foreign && fl_len != 0x93000u)
        return -7;
#endif
    if (own && !official && !foreign) {
        rc = elite_stage_loader(ota_off, len, c, mine);
        if (rc)
            return rc;
    } else {
""" + official + """        /* Another firmware's loader: hand over only to one the boot stub would also start. */
        if (foreign && ota_staged() != len + 32u)
            return -12;
    }
""" + source[stop:]
