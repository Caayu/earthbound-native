// Initial CPU-to-SPC transfer protocol, implemented at port level.
// https://snes.nesdev.org/wiki/S-SMP
// Included in the filtered APU translation unit. While reset is pending,
// PC holds the destination, X the phase, Y the next packet number,
// and A counts cycles between reading a token and sampling the other ports.
static bool spc_upload(Apu* apu) {
    Spc* cpu = apu->spc;
    if (!cpu->resetWanted) return false;

    enum { ready, first_packet, transferring };
    const uint8_t token = apu->inPorts[0];
    if (cpu->x == ready) {
        apu->outPorts[0] = 0xaa;
        apu->outPorts[1] = 0xbb;
        if (token != 0xcc) return true;
    } else if (token != cpu->y) {
        // A forward skip signals a new block or the execution address.
        if (cpu->x == first_packet || (uint8_t)(token - cpu->y) >= 128) return true;
    }

    // A 16-bit store to $2140 writes the token before the payload. LakeSnes
    // synchronizes the APU between the two bus writes. Allow two SPC cycles
    // for the separate port read before consuming or acknowledging either.
    if (++cpu->a < 3) return true;
    cpu->a = 0;
    if (cpu->x != ready && token == cpu->y) {
        apu->ram[cpu->pc++] = apu->inPorts[1];
        apu->outPorts[0] = token;
        cpu->y++;
        cpu->x = transferring;
        return true;
    }

    cpu->pc = (uint16_t)(apu->inPorts[2] | (apu->inPorts[3] << 8));
    apu->outPorts[0] = token;
    cpu->y = 0;
    if (apu->inPorts[1] != 0) {
        cpu->x = first_packet;
        return true;
    }
    cpu->resetWanted = false;
    cpu->sp = 0xef;
    cpu->x = 0;
    cpu->z = true;
    return false;
}
