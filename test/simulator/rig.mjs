// A simulated DK61: RP2040, shift registers, key matrix, multiplexers and a USB host that speaks MIDI.
import fs from 'node:fs'
import {Simulator} from 'rp2040js'
import {bootromB1} from './bootrom.mjs'
import {setDeviceAddressPacket, setDeviceConfigurationPacket} from './node_modules/rp2040js/dist/esm/usb/setup.js'

export class Rig {
    constructor(bin) {
        this.sim = new Simulator();
        const mcu = (this.mcu = this.sim.rp2040)
        mcu.loadBootrom(bootromB1);
        mcu.flash.fill(0xff);
        mcu.flash.set(fs.readFileSync(bin), 0)
        mcu.core.PC = 0x10000000;
        this.hookFlash();
        mcu.logger = {
            debug() {
            }, info() {
            }, warn() {
            }, error() {
            }
        }
        this.keys = Array.from({length: 88}, () => [0, 0]);
        this.buttons = 0xffff;
        this.knobs = Array(13).fill(2048)
        this.din = [];
        this.usb = [];
        this.lampOn = Array(16).fill(0);
        this.lampSince = 0;
        this.leds = 0
        for (const pio of mcu.pio) pio.run = () => {}
        mcu.uart[0].onByte = (b) => this.din.push(b)
        const pin = (n) => mcu.gpio[n], high = (n) => pin(n).value === 1
        const chain = (clk, latch, dout, din, bytes, load, latched) => {
            let n = 0, input = 0, shifted = []
            const present = () => {
                const i = Math.min(n, bytes * 8 - 1);
                pin(din).setInputValue(!!((input >> ((i >> 3) * 8 + 7 - (i % 8))) & 1))
            }
            pin(latch).addListener((s) => {
                if (s === 0) {
                    n = 0;
                    input = load();
                    present()
                } else if (s === 1) {
                    input = load();
                    present();
                    let v = 0;
                    const last = shifted.slice(-bytes * 8)
                    last.forEach((b, i) => {
                        if (b) v |= 1 << ((bytes - 1 - (i >> 3)) * 8 + (i % 8))
                    });
                    latched?.(v);
                }
            })
            pin(clk).addListener((s, o) => {
                if (s === 1 && o === 0) {
                    shifted.push(high(dout));
                    if (shifted.length > 64) shifted.splice(0, 32);
                    n++;
                    present()
                }
            })
        }
        chain(2, 3, 5, 4, 3, () => {
            let v = 0
            for (let c = 0; c < 8; c++) if (high(18 + c)) for (let g = 0; g < 11; g++) {
                const k = this.keys[c + g * 8];
                if (k[0]) v |= 1 << g;
                if (k[1]) v |= 1 << (g + 11)
            }
            return v
        })
        chain(6, 7, 8, 9, 2, () => this.buttons, (v) => {
            this.account();
            this.leds = v
        })
        mcu.adc.onADCRead = () => {
            const i = high(10) | (high(11) << 1) | (high(12) << 2);
            const k = !high(13) ? i : !high(14) ? 8 + i : 0
            this.sim.clock.createAlarm(() => mcu.adc.completeADCRead(this.knobs[k] ?? 0, false)).schedule(2000)
        }
        const usb = mcu.usbCtrl;
        let step = 0;
        this.out = [];
        this.armed = null
        usb.onUSBEnabled = () => usb.resetDevice();
        usb.onResetReceived = () => {
            step = 0;
            usb.sendSetupPacket(setDeviceAddressPacket(1))
        }
        usb.onEndpointWrite = (ep, buf) => {
            if (ep === 0 && !buf.length) {
                if (step++ === 0) usb.sendSetupPacket(setDeviceConfigurationPacket(1)); else this.mounted = true
            } else if (ep === 1) for (let i = 0; i < buf.length; i += 4) this.usb.push([...buf.slice(i, i + 4)])
        }
        usb.onEndpointRead = (ep, size) => {
            if (ep === 1) {
                this.armed = size;
                this.flush()
            }
        }
    }

    get ms() {
        return this.sim.clock.nanos / 1e6
    }

    // The simulated chip cannot write its flash, so the two boot ROM functions for that are replaced here.
    hookFlash() {
        const rom = new Uint8Array(bootromB1.buffer), half = (a) => rom[a] | (rom[a + 1] << 8)
        const find = (name) => {
            for (let a = half(0x14); half(a); a += 4) if (half(a) === (name.charCodeAt(0) | (name.charCodeAt(1) << 8))) return half(a + 2) & ~1
        }
        this.erase = find('RE');
        this.program = find('RP')
    }

    step() {
        const {core, flash} = this.mcu, r = core.registers
        if (core.PC === this.erase) flash.fill(0xff, r[0], r[0] + r[1])
        else if (core.PC === this.program) for (let i = 0; i < r[2]; i++) flash[r[0] + i] = this.mcu.readUint8(r[1] + i)
        else return core.executeInstruction()
        core.PC = r[14] & ~1
        return 1
    }

    // The simulator runs the PIO whenever it likes. Here it keeps pace with the processor.
    runPio(cycles) {
        for (const pio of this.mcu.pio) for (const machine of pio.machines) {
            if (!machine.enabled) continue
            if (machine.waiting && machine.txFIFO.empty) { // nothing to do until the next start()
                machine.budget = 0
                continue
            }
            machine.budget = (machine.budget ?? 0) + cycles / (machine.clockDivInt || 65536)
            while (machine.budget >= 1) {
                const before = machine.cycles
                machine.step()
                machine.budget -= Math.max(1, machine.cycles - before)
                pio.checkChangedPins()
            }
        }
    }

    account() {
        const t = this.ms;
        for (let i = 0; i < 16; i++) if ((this.leds >> i) & 1) this.lampOn[i] += t - this.lampSince;
        this.lampSince = t
    }

    measure(ms) {
        this.account();
        this.lampOn.fill(0);
        const a = this.ms;
        this.run(ms);
        this.account();
        return this.lampOn.map((v) => v / (this.ms - a))
    }

    flush() {
        if (this.armed == null || !this.out.length) return;
        const b = this.out.splice(0, 16).flat();
        this.armed = null;
        this.mcu.usbCtrl.endpointReadDone(1, new Uint8Array(b))
    }

    cc(ch, cc, v) {
        this.out.push([0xb, 0xb0 | (ch - 1), cc, v]);
        this.flush()
    }

    sysex(cmd, data = []) {
        const m = [0xf0, 0x7d, 0x44, 0x4b, cmd, ...data, 0xf7]
        for (let i = 0; i < m.length; i += 3) {
            const l = m.length - i;
            this.out.push([l > 3 ? 4 : 4 + l, m[i], m[i + 1] ?? 0, m[i + 2] ?? 0])
        }
        this.flush()
    }

    replies() {
        const all = [];
        let cur = [];
        for (const p of this.usb) {
            const c = p[0] & 15;
            if (c < 4 || c > 7) continue;
            cur.push(...p.slice(1, 1 + (c === 4 ? 3 : c - 4)));
            if (c > 4) {
                all.push(cur);
                cur = []
            }
        }
        return all
    }

    run(ms) {
        const {mcu, clock} = {mcu: this.mcu, clock: this.sim.clock}, end = clock.nanos + ms * 1e6
        while (clock.nanos < end) {
            if (mcu.core.waiting) clock.tick(Math.min(clock.nanosToNextAlarm, end - clock.nanos) || 1)
            else {
                const cycles = this.step()
                clock.tick(cycles * 8)
                this.runPio(cycles)
            }
        }
    }

    press(b, ms = 30) {
        this.buttons &= ~(1 << b);
        this.run(ms);
        this.buttons |= 1 << b;
        this.run(30)
    }

    hold(b) {
        this.buttons &= ~(1 << b);
        this.run(20)
    }

    release(b) {
        this.buttons |= 1 << b;
        this.run(20)
    }

    down(note, travel = 10) {
        const k = this.keys[note - 9];
        k[0] = 1;
        this.run(travel);
        k[1] = 1;
        this.run(5)
    }

    up(note) {
        this.keys[note - 9] = [0, 0];
        this.run(8)
    }
}
