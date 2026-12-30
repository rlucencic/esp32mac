/*
 * The chips the emulation only has to keep the ROM and system happy:
 *
 *   SCC 8530   registers and status, no serial data and no interrupts
 *              (the mouse goes through low memory or ADB instead)
 *   IWM        mode and status registers; the disk driver is replaced, so
 *              no drive is ever read through it
 *   SCSI 5380  an empty bus: arbitration works, selection finds no device
 */
#include <string.h>
#include "mac_internal.h"
#ifdef MAC_SCSI
#include <stdio.h>
#include "scsi.h"
#endif

/* ---- SCC: $9FFFF8 reads, $BFFFF9 writes; A1 = channel A, A2 = data ---- */

#define SCC_RX_SIZE 256
#define LT_FRAME_MAX 608

static struct {
    uint8_t pointer;
    uint8_t wr[2][16];
    uint8_t rx[2][SCC_RX_SIZE];
    volatile uint32_t rx_head[2], rx_tail[2];
    /* LocalTalk (SDLC on Channel B, ch == 0) */
    uint8_t lt_tx[LT_FRAME_MAX];
    int lt_tx_len;
    uint8_t lt_rx[LT_FRAME_MAX];
    int lt_rx_len, lt_rx_pos;
    bool lt_rx_eof;
} scc;

static bool scc_is_sdlc(int ch)
{
    return ch == 0 && (scc.wr[0][4] & 0x30) == 0x20;
}

void mac_localtalk_receive(const uint8_t *frame, int len)
{
    if (!frame || len < 3 || len > LT_FRAME_MAX || scc.lt_rx_pos < scc.lt_rx_len) {
        return;
    }
    memcpy(scc.lt_rx, frame, (size_t)len);
    scc.lt_rx_len = len;
    scc.lt_rx_pos = 0;
    scc.lt_rx_eof = false;
}

void scc_reset(void)
{
    memset(&scc, 0, sizeof(scc));
}

void mac_serial_receive(int channel, uint8_t byte)
{
    if (channel < 0 || channel > 1) {
        return;
    }
    uint32_t head = scc.rx_head[channel];
    if (head - __atomic_load_n(&scc.rx_tail[channel], __ATOMIC_ACQUIRE) < SCC_RX_SIZE) {
        scc.rx[channel][head & (SCC_RX_SIZE - 1)] = byte;
        __atomic_store_n(&scc.rx_head[channel], head + 1, __ATOMIC_RELEASE);
    }
}

static bool scc_rx_avail(int ch)
{
    if (scc_is_sdlc(ch) && scc.lt_rx_pos < scc.lt_rx_len) {
        return true;
    }
    return scc.rx_tail[ch] != __atomic_load_n(&scc.rx_head[ch], __ATOMIC_ACQUIRE);
}

static uint8_t scc_rx_pop(int ch)
{
    if (scc_is_sdlc(ch) && scc.lt_rx_pos < scc.lt_rx_len) {
        uint8_t b = scc.lt_rx[scc.lt_rx_pos++];
        scc.lt_rx_eof = (scc.lt_rx_pos >= scc.lt_rx_len);
        return b;
    }
    uint32_t tail = scc.rx_tail[ch];
    uint32_t head = __atomic_load_n(&scc.rx_head[ch], __ATOMIC_ACQUIRE);
    if (tail == head) {
        return 0;
    }
    uint8_t b = scc.rx[ch][tail & (SCC_RX_SIZE - 1)];
    __atomic_store_n(&scc.rx_tail[ch], tail + 1, __ATOMIC_RELEASE);
    return b;
}

static void scc_lt_flush_tx(void)
{
    if (scc.lt_tx_len >= 3 && mac.localtalk_tx) {
        mac.localtalk_tx(scc.lt_tx, scc.lt_tx_len);
    }
    scc.lt_tx_len = 0;
}

bool scc_interrupts_enabled(void)
{
    return (scc.wr[0][9] & 0x08) != 0;      /* MIE */
}

uint8_t scc_read(uint32_t address)
{
    int ch = (address >> 1) & 1;            /* 1 = A (Modem), 0 = B (Printer) */
    if (address & 4) {
        return scc_rx_pop(ch);
    }
    uint8_t reg = scc.pointer;
    scc.pointer = 0;
    switch (reg) {
    case 0:
        /* Tx buffer empty, DCD and CTS high (no mouse movement), Tx underrun, + RX avail */
        return (uint8_t)(0x04 | 0x08 | 0x20 | 0x40 | (scc_rx_avail(ch) ? 0x01 : 0x00));
    case 1:
        return (uint8_t)(0x01 | 0x06 | (scc_is_sdlc(ch) && scc.lt_rx_eof ? 0x80 : 0x00));
    case 2:
        return scc.wr[0][2];                /* vector (shared register) */
    case 3:
        return 0;                           /* no interrupts pending */
    case 8:
        return scc_rx_pop(ch);
    case 10:
        return 0;
    case 12: case 13:
        return scc.wr[ch][reg];
    case 15:
        return scc.wr[ch][15] & 0xFA;
    default:
        return 0;
    }
}

void scc_write(uint32_t address, uint8_t v)
{
    int ch = (address >> 1) & 1;
    if (address & 4) {
        if (scc_is_sdlc(ch)) {
            if (scc.lt_tx_len < LT_FRAME_MAX) {
                scc.lt_tx[scc.lt_tx_len++] = v;
            }
        } else if (mac.serial_tx) {
            mac.serial_tx(ch, v);
        }
        return;
    }
    uint8_t reg = scc.pointer;
    scc.pointer = 0;
    if (reg == 0) {
        uint8_t cmd = (v >> 3) & 7;
        uint8_t crc_cmd = (v >> 6) & 3;
        scc.pointer = v & 7;
        if (cmd == 1) {
            scc.pointer |= 8;               /* point high */
        } else if (cmd == 6 && ch == 0) {
            scc.lt_rx_eof = false;          /* error reset */
        }
        if (crc_cmd == 3 && scc_is_sdlc(ch)) {
            scc_lt_flush_tx();              /* Reset Tx Underrun/EOM -> end of LLAP frame */
        }
        return;
    }
    if (reg == 8) {
        if (scc_is_sdlc(ch)) {
            if (scc.lt_tx_len < LT_FRAME_MAX) {
                scc.lt_tx[scc.lt_tx_len++] = v;
            }
        } else if (mac.serial_tx) {
            mac.serial_tx(ch, v);
        }
        return;
    }
    if (reg == 5 && ch == 0 && (scc.wr[0][5] & 0x08) && !(v & 0x08)) {
        scc_lt_flush_tx();                  /* Tx disabled: flush pending LLAP frame */
    }
    if (reg == 2 || reg == 9) {
        /* Shared between the channels */
        scc.wr[0][reg] = scc.wr[1][reg] = v;
        if (reg == 9 && (v & 0xC0) == 0xC0) {
            /* Hardware reset */
            uint8_t wr9 = v & ~0xC0;
            memset(scc.wr, 0, sizeof(scc.wr));
            scc.wr[0][9] = scc.wr[1][9] = wr9;
        }
        return;
    }
    scc.wr[ch][reg] = v;
}

/* ---- IWM: $DFE1FF + n * $200; even n = line off, odd n = line on ---- */

#define IWM_Q6      0x40
#define IWM_Q7      0x80
#define IWM_MOTOR   0x10

static struct {
    uint8_t lines;
    uint8_t mode;
    uint8_t status;
} iwm;

void iwm_reset(void)
{
    memset(&iwm, 0, sizeof(iwm));
}

uint8_t iwm_access(uint32_t address, bool write, uint8_t value)
{
    int n = (address >> 9) & 0xF;
    uint8_t result = 0;
    if (n == 0x0E && !write) {
        /* Q7 low access reads the register Q6/Q7 select now */
        switch ((iwm.lines >> 6) & 3) {
        case 1:     /* Q6 high: status */
            result = iwm.status;
            break;
        case 2:     /* Q7 high: handshake */
            result = 0x80;
            break;
        default:    /* data: no disk turning */
            break;
        }
    }
    if (n == 0x0F && write && !(iwm.lines & IWM_MOTOR)) {
        /* Q7 high access with the drive off writes the mode register */
        iwm.mode = value;
        iwm.status = (iwm.status & 0xE0) | (value & 0x1F);
    }
    uint8_t line = 1 << (n >> 1);
    if (n & 1) {
        iwm.lines |= line;
    } else {
        iwm.lines &= ~line;
    }
    if (line == IWM_MOTOR) {
        iwm.status = (n & 1) ? iwm.status | 0x20 : iwm.status & ~0x20;
    }
    return result;
}

/* ---- SCSI: register n at $580000 + n * $10, reads even, writes odd ---- */

enum { CDR, ICR, MR, TCR, CSR, BSR, IDR, RST };
#define ICR_DBUS    0x01
#define ICR_ATN     0x02
#define ICR_SEL     0x04
#define ICR_BSY     0x08
#define ICR_ACK     0x10
#define ICR_LA      0x20
#define ICR_AIP     0x40
#define ICR_RST     0x80
#define MR_ARB      0x01
#define MR_DMA      0x02
#define CSR_SEL     0x02
#define CSR_IO      0x04
#define CSR_CD      0x08
#define CSR_MSG     0x10
#define CSR_REQ     0x20
#define CSR_BSY     0x40
#define CSR_RST     0x80
#define BSR_ACK     0x01
#define BSR_ATN     0x02
#define BSR_PHSM    0x08
#define BSR_IRQ     0x10
#define BSR_DRQ     0x40

static struct {
    uint8_t rd[8];
    uint8_t wr[8];
#ifdef MAC_SCSI
    scsi_target_t dev;
    FILE *f;
    char path[256];
    uint64_t size;
    bool dirty;
    bool selected;
    bool req;
    bool prev_ack;
    uint8_t cur_in;
    uint8_t cdb[16];
    int cdb_pos;
    int dma_dir;    /* 0 none, 1 tx (DATA_OUT), 2 rx (DATA_IN) */
#endif
} scsi;

#ifdef MAC_SCSI

static bool mac_scsi_img_read(void *ctx, uint64_t offset, void *buf, uint32_t bytes)
{
    (void)ctx;
    return scsi.f && fseeko(scsi.f, (off_t)offset, SEEK_SET) == 0 && fread(buf, 1, bytes, scsi.f) == bytes;
}

static bool mac_scsi_img_write(void *ctx, uint64_t offset, const void *buf, uint32_t bytes)
{
    (void)ctx;
    if (!scsi.f || fseeko(scsi.f, (off_t)offset, SEEK_SET) != 0 || fwrite(buf, 1, bytes, scsi.f) != bytes) {
        return false;
    }
    scsi.dirty = true;
    return true;
}

static void mac_scsi_set_medium(void)
{
    scsi_io_t io = { .read = mac_scsi_img_read, .write = mac_scsi_img_write, .ctx = NULL };
    scsi_medium(&scsi.dev, &io, scsi.f ? scsi.size : 0, false);
}

static void scsi_prefetch(void)
{
    if (!scsi.selected) {
        scsi.req = false;
        return;
    }
    switch (scsi.dev.phase) {
    case SCSI_PHASE_FREE:
        scsi.selected = false;
        scsi.req = false;
        scsi.dma_dir = 0;
        break;
    case SCSI_PHASE_MSG_OUT:
    case SCSI_PHASE_COMMAND:
    case SCSI_PHASE_DATA_OUT:
        scsi.req = true;
        break;
    case SCSI_PHASE_DATA_IN:
        if (scsi_data_in(&scsi.dev, &scsi.cur_in, 1) == 1) {
            scsi.req = true;
        } else {
            scsi_prefetch();
        }
        break;
    case SCSI_PHASE_STATUS:
        scsi.cur_in = scsi_status(&scsi.dev);
        scsi.req = true;
        break;
    case SCSI_PHASE_MSG_IN:
        scsi.cur_in = scsi_message_in(&scsi.dev);
        scsi.req = true;
        break;
    }
}

static uint8_t scsi_phase_bits(void)
{
    if (!scsi.selected) {
        return 0;
    }
    switch (scsi.dev.phase) {
    case SCSI_PHASE_DATA_IN:  return CSR_IO;
    case SCSI_PHASE_COMMAND:  return CSR_CD;
    case SCSI_PHASE_STATUS:   return CSR_CD | CSR_IO;
    case SCSI_PHASE_MSG_OUT:  return CSR_MSG | CSR_CD;
    case SCSI_PHASE_MSG_IN:   return CSR_MSG | CSR_CD | CSR_IO;
    default:                  return 0;
    }
}

static void scsi_refresh_regs(void)
{
    uint8_t csr = scsi_phase_bits();
    if (scsi.wr[ICR] & ICR_RST) csr |= CSR_RST;
    if (scsi.wr[ICR] & ICR_SEL) csr |= CSR_SEL;
    if (scsi.selected || (scsi.wr[ICR] & ICR_BSY)) csr |= CSR_BSY;
    if (scsi.req) csr |= CSR_REQ;
    scsi.rd[CSR] = csr;

    uint8_t bsr = 0;
    if (scsi.wr[ICR] & ICR_ACK) bsr |= BSR_ACK;
    if (scsi.wr[ICR] & ICR_ATN) bsr |= BSR_ATN;
    bool phsm = scsi.selected && (((csr >> 2) & 7) == (scsi.wr[TCR] & 7));
    if (phsm) bsr |= BSR_PHSM;
    if ((scsi.wr[MR] & MR_DMA) && scsi.selected && phsm &&
        ((scsi.dma_dir == 2 && scsi.dev.phase == SCSI_PHASE_DATA_IN) ||
         (scsi.dma_dir == 1 && scsi.dev.phase == SCSI_PHASE_DATA_OUT))) {
        bsr |= BSR_DRQ;
    }
    scsi.rd[BSR] = bsr;
    scsi.rd[CDR] = scsi.selected && (csr & CSR_IO) ? scsi.cur_in : scsi.wr[CDR];
    scsi.rd[IDR] = scsi.cur_in;
    scsi.rd[MR] = scsi.wr[MR];
    scsi.rd[TCR] = scsi.wr[TCR];
}

void scsi_reset(void)
{
    FILE *keep_f = scsi.f;
    char keep_path[256];
    memcpy(keep_path, scsi.path, sizeof(keep_path));
    uint64_t keep_size = scsi.size;
    bool keep_dirty = scsi.dirty;
    memset(&scsi, 0, sizeof(scsi));
    scsi.f = keep_f;
    memcpy(scsi.path, keep_path, sizeof(keep_path));
    scsi.size = keep_size;
    scsi.dirty = keep_dirty;
    static const scsi_drive_t drive = {
        .type = SCSI_DISK, .vendor = "APPLE", .product = "HD SC 40", .revision = "1.0", .block = 512, .ansi = 1,
    };
    scsi_init(&scsi.dev);
    scsi_attach(&scsi.dev, &drive);
    mac_scsi_set_medium();
}

static void scsi_update(void)
{
    if (scsi.wr[ICR] & ICR_RST) {
        scsi.selected = false;
        scsi.req = false;
        scsi.prev_ack = false;
        scsi.cdb_pos = 0;
        scsi.dma_dir = 0;
        scsi_bus_reset(&scsi.dev);
        memset(scsi.rd, 0, sizeof(scsi.rd));
        scsi.rd[ICR] = ICR_RST;
        scsi.rd[CSR] = CSR_RST;
        scsi.rd[BSR] = BSR_IRQ;
        mac_poke16(0xB22, mac_peek16(0xB22) | 0x8000);
        return;
    }
    scsi.rd[ICR] = scsi.wr[ICR] & ~(ICR_AIP | ICR_LA);
    if ((scsi.wr[MR] & MR_ARB) && (scsi.wr[CDR] & 0x80) && !scsi.selected) {
        scsi.rd[ICR] |= ICR_AIP;
    }
    /* Target selection: SEL asserted, BSY not asserted by initiator, SCSI ID 0 present */
    if ((scsi.wr[ICR] & ICR_SEL) && !(scsi.wr[ICR] & ICR_BSY) && !scsi.selected) {
        if (scsi.f && (scsi.wr[CDR] & 0x01) && scsi_select(&scsi.dev, (scsi.wr[ICR] & ICR_ATN) != 0)) {
            scsi.selected = true;
            scsi.cdb_pos = 0;
            scsi_prefetch();
        }
    }
    /* PIO ACK handshake */
    bool ack = (scsi.wr[ICR] & ICR_ACK) != 0;
    if (scsi.selected) {
        scsi_attention(&scsi.dev, (scsi.wr[ICR] & ICR_ATN) != 0);
        if (ack && !scsi.prev_ack && scsi.req) {
            scsi.req = false;
            switch (scsi.dev.phase) {
            case SCSI_PHASE_MSG_OUT:
                scsi_message_out(&scsi.dev, scsi.wr[CDR]);
                break;
            case SCSI_PHASE_COMMAND:
                if (scsi.cdb_pos < 16) {
                    scsi.cdb[scsi.cdb_pos++] = scsi.wr[CDR];
                }
                if (scsi.cdb_pos >= scsi_cdb_length(scsi.cdb[0])) {
                    scsi_command(&scsi.dev, scsi.cdb, scsi.cdb_pos);
                    scsi.cdb_pos = 0;
                }
                break;
            case SCSI_PHASE_DATA_OUT: {
                uint8_t b = scsi.wr[CDR];
                scsi_data_out(&scsi.dev, &b, 1);
                break;
            }
            default:
                break;
            }
        } else if (!ack && scsi.prev_ack) {
            scsi_prefetch();
        }
    }
    scsi.prev_ack = ack;
    scsi_refresh_regs();
}

uint8_t scsi_read(uint32_t address)
{
    if (address & 1) {
        return 0;
    }
    /* Pseudo-DMA read (A9 = 0x200) */
    if ((address & 0x200) && scsi.selected && scsi.dev.phase == SCSI_PHASE_DATA_IN) {
        uint8_t b = scsi.cur_in;
        scsi_prefetch();
        scsi_refresh_regs();
        return b;
    }
    int reg = (address >> 4) & 7;
    if (reg == RST) {
        scsi.rd[BSR] &= (uint8_t)~BSR_IRQ;
        return 0;
    }
    scsi_refresh_regs();
    return scsi.rd[reg];
}

void scsi_write(uint32_t address, uint8_t v)
{
    if (!(address & 1)) {
        return;
    }
    /* Pseudo-DMA write (A9 = 0x200) */
    if ((address & 0x200) && scsi.selected && scsi.dev.phase == SCSI_PHASE_DATA_OUT) {
        scsi_data_out(&scsi.dev, &v, 1);
        scsi_prefetch();
        scsi_refresh_regs();
        return;
    }
    int reg = (address >> 4) & 7;
    scsi.wr[reg] = v;
    if (reg == BSR) {
        scsi.dma_dir = 1;           /* Start DMA Send */
    } else if (reg == RST) {
        scsi.dma_dir = 2;           /* Start DMA Initiator Receive */
    } else if (reg == MR && !(v & MR_DMA)) {
        scsi.dma_dir = 0;
    }
    scsi_update();
}

bool mac_scsi_insert(const char *path)
{
    mac_scsi_eject();
    FILE *f = fopen(path, "r+b");
    if (!f) {
        return false;
    }
    fseeko(f, 0, SEEK_END);
    off_t sz = ftello(f);
    if (sz < 512 * 64) {
        fclose(f);
        return false;
    }
    scsi.f = f;
    scsi.size = (uint64_t)sz & ~(uint64_t)511;
    snprintf(scsi.path, sizeof(scsi.path), "%s", path);
    mac_scsi_set_medium();
    MAC_LOGI("SCSI 0: %s (%llu blocks)", path, (unsigned long long)(scsi.size / 512));
    return true;
}

void mac_scsi_eject(void)
{
    if (scsi.f) {
        fclose(scsi.f);
        scsi.f = NULL;
    }
    scsi.path[0] = 0;
    scsi.size = 0;
    scsi.dirty = false;
    mac_scsi_set_medium();
}

const char *mac_scsi_path(void) { return scsi.f ? scsi.path : NULL; }
uint64_t mac_scsi_size(void) { return scsi.f ? scsi.size : 0; }
bool mac_scsi_dirty(void) { return scsi.dirty; }
void mac_scsi_flush(void) { if (scsi.f && scsi.dirty) { fflush(scsi.f); scsi.dirty = false; } }
void mac_scsi_status(uint32_t *reads, uint32_t *writes, bool *active)
{
    *reads = scsi.dev.reads;
    *writes = scsi.dev.writes;
    *active = scsi.dev.phase != SCSI_PHASE_FREE;
}

#else

void scsi_reset(void)
{
    memset(&scsi, 0, sizeof(scsi));
}

static void scsi_update(void)
{
    if (scsi.wr[ICR] & ICR_RST) {
        memset(scsi.rd, 0, sizeof(scsi.rd));
        scsi.rd[ICR] = ICR_RST;
        scsi.rd[CSR] = 0x80;
        scsi.rd[BSR] = 0x10;
        /* The SCSI Manager's flag that the bus was reset */
        mac_poke16(0xB22, mac_peek16(0xB22) | 0x8000);
        return;
    }
    scsi.rd[ICR] = scsi.wr[ICR] & ~(ICR_AIP | ICR_LA);
    scsi.rd[CSR] &= ~0x80;
    if ((scsi.wr[MR] & MR_ARB) && (scsi.wr[CDR] & 0x80)) {
        /* Arbitration in progress, not lost, nobody else on the bus */
        scsi.rd[ICR] |= ICR_AIP;
        scsi.rd[CDR] = 0;
    }
    if (scsi.wr[ICR] & ICR_SEL) {
        scsi.rd[CSR] |= 0x02;
        scsi.rd[BSR] = 0x10;
    } else {
        scsi.rd[CSR] &= ~0x02;
    }
    scsi.rd[MR] = scsi.wr[MR];
    scsi.rd[TCR] = scsi.wr[TCR];
}

uint8_t scsi_read(uint32_t address)
{
    if (address & 1) {
        return 0;
    }
    return scsi.rd[(address >> 4) & 7];
}

void scsi_write(uint32_t address, uint8_t v)
{
    if (!(address & 1)) {
        return;
    }
    scsi.wr[(address >> 4) & 7] = v;
    scsi_update();
}

bool mac_scsi_insert(const char *path) { (void)path; return false; }
void mac_scsi_eject(void) {}
const char *mac_scsi_path(void) { return NULL; }
uint64_t mac_scsi_size(void) { return 0; }
bool mac_scsi_dirty(void) { return false; }
void mac_scsi_flush(void) {}
void mac_scsi_status(uint32_t *reads, uint32_t *writes, bool *active) { *reads = *writes = 0; *active = false; }

#endif
