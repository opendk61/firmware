import assert from 'node:assert/strict'
import fs from 'node:fs'
import {test} from 'node:test'
import {Rig} from './rig.mjs'

const BIN = '../../build-simulator/dk61.bin'

// Bits in the panel's shift register
const PERC_THIRD = 3, PERC_FAST = 4, PERC_SOFT = 5, MANUAL = 6, PERC_ON = 7, TYPE = 8, VIBRATO = 9, ROTARY = 10
const PROG_DOWN = 11, PROG_UP = 12, SHIFT = 13
const RING = [15, 0, 10, 11, 12, 13], UPPER = 2, LOWER = 3, PEDALS = 4, TRANSPOSE = 8, VIBRATO_LAMP = 9, TYPE_LAMP = 14

const VELOCITY = [5, 0, 6, 23, 7, 74, 9, 0, 10, 127, 13, 66, 14, 47, 15, 64, 16, 61, 17, 1, 18, 100, 19, 100, 20, 1, 22, 0, 23, 24, 24, 2, 25, 64, 26, 0, 28, 127, 29, 127, 30, 1] // settings of the editor: Crumar's curve
const PANIC = [0xb0, 123, 0]
const C4 = 60, OCTAVE_DOWN = 71, OCTAVE_RESET = 72, OCTAVE_UP = 74, VELOCITY_ON = 95, VELOCITY_OFF = 96

function device(flash) {
    const rig = new Rig(BIN)
    if (flash) rig.mcu.flash.set(flash)
    rig.run(200)
    // What the 5-pin socket sends while something happens
    rig.during = (action, wait = 30) => {
        const start = rig.din.length
        action()
        rig.run(wait)
        return rig.din.slice(start)
    }
    rig.lit = () => rig.measure(20).flatMap((x, lamp) => (x > 0.5 ? [lamp] : []))
    rig.withShift = (action) => {
        rig.hold(SHIFT)
        action()
        rig.release(SHIFT)
    }
    rig.play = (note, travel = 10) => {
        rig.down(note, travel)
        rig.up(note)
    }
    rig.set = (note) => rig.withShift(() => rig.play(note))
    return rig
}

test('velocity: slow is quiet, fast is loud, and it can be switched off', () => {
    const d = device()
    const loud = d.during(() => d.play(60, 2))[2], quiet = d.during(() => d.play(60, 80))[2]
    assert.ok(loud > 110 && quiet < 30, `${loud} ${quiet}`)
    d.set(VELOCITY_OFF)
    for (const note of [36, 61, 96]) assert.deepEqual(d.during(() => d.play(note)), [0x90, note, 127, 0x80, note, 64])
    d.set(VELOCITY_ON)
    assert.ok(d.during(() => d.play(60))[2] < 120)
})

test('sends the same over USB', () => {
    const d = device()
    d.usb.length = 0
    const sent = d.during(() => {
        d.play(60)
        d.press(PERC_ON)
    })
    assert.deepEqual(d.usb.flatMap((p) => p.slice(1)), sent)
})

test('SHIFT silences everything at once, nothing hangs, and its keys make no sound', () => {
    const d = device()
    d.set(VELOCITY_OFF)
    const sent = d.during(() => {
        d.down(60)
        d.hold(SHIFT)
        d.up(60)
        d.release(SHIFT)
    })
    assert.deepEqual(sent, [0x90, 60, 127, 0x80, 60, 0, ...PANIC])
    assert.deepEqual(d.during(() => d.set(84)), PANIC)
})

test('channel, for notes and controls', () => {
    const d = device()
    d.set(VELOCITY_OFF)
    for (let channel = 0; channel < 16; channel++) {
        d.set(36 + channel)
        assert.deepEqual(d.during(() => d.play(60)), [0x90 + channel, 60, 127, 0x80 + channel, 60, 64])
    }
    assert.deepEqual(d.during(() => d.press(PERC_ON)), [0xbf, 66, 127])
})

test('transpose and octave', () => {
    const d = device()
    const played = () => d.during(() => d.play(60))[1]
    for (const key of [77, 91, 84]) {
        d.set(key)
        assert.equal(played(), 60 + key - 84)
        assert.equal(d.lit().includes(TRANSPOSE), key !== 84)
    }
    d.set(OCTAVE_UP)
    d.set(OCTAVE_UP)
    assert.equal(played(), 84)
    d.set(OCTAVE_RESET)
    assert.equal(played(), 60)
    for (let i = 0; i < 5; i++) d.set(OCTAVE_DOWN)
    assert.equal(played(), 24)
    d.set(77)
    assert.deepEqual(d.during(() => d.play(36)), []) // below the lowest MIDI note
})

test('key modes, shown on the ring', () => {
    const d = device(), before = d.lit()
    const key = (upper, lower, ms) => {
        d.keys[60 - 9] = [upper, lower]
        d.run(ms)
    }
    const stroke = () => d.during(() => {
        key(1, 0, 10)
        key(1, 1, 40)
        key(1, 0, 20)
        key(1, 1, 20)
        key(1, 0, 20)
        key(0, 0, 10)
    })
    // VEL and NO-VEL switch, C4 and D4 do nothing
    ;[[VELOCITY_ON, 0], [62, 0], [VELOCITY_OFF, 1], [60, 1]].forEach(([setupKey, mode]) => {
        d.hold(SHIFT)
        d.play(setupKey)
        assert.deepEqual(d.lit().filter((lamp) => RING.includes(lamp)), [RING[mode]])
        d.release(SHIFT)
        const sent = stroke()
        assert.equal(sent.length, 6)
        assert.equal(sent[2] === 127, mode === 1)
    })
    assert.deepEqual(d.lit(), before)
})

test('organ: the velocity can be chosen, and survives power off', () => {
    const d = device()
    const velocity = (rig) => rig.during(() => rig.play(60, 5))[2]
    const choose = (value) => {
        d.sysex(0x11, [28, value])
        d.run(20)
    }
    const normal = velocity(d)
    choose(100)
    assert.ok(Math.abs(velocity(d) - normal) <= 1) // only for the organ
    d.set(VELOCITY_OFF)
    for (const value of [1, 64, 127, 100]) {
        choose(value)
        assert.equal(velocity(d), value)
    }
    choose(0) // out of range
    assert.equal(velocity(d), 100)
    d.run(2500)
    assert.equal(velocity(device(d.mcu.flash)), 100)
})

test('split: the lower keys have a channel, octave and key mode of their own, and it survives power off', () => {
    const d = device()
    const set = (...changes) => {
        d.sysex(0x11, changes)
        d.run(20)
    }
    const note = (channel, number, off = 64) => [0x90 + channel, number, 127, 0x80 + channel, number, off]
    const played = (rig, key) => rig.during(() => rig.play(key))
    set(2, 1, 24, 5, 25, 65, 26, 1) // organ in both parts
    assert.deepEqual(played(d, 59), note(0, 59)) // still off
    set(22, 1)
    assert.deepEqual(played(d, 59), note(4, 71))
    assert.deepEqual(played(d, 60), note(0, 60))
    assert.ok(!d.lit().includes(TRANSPOSE))
    set(3, 62, 4, 63) // transpose is for both, octave only for the upper part
    assert.deepEqual(played(d, 59), note(4, 69))
    assert.deepEqual(played(d, 60), note(0, 46))
    set(3, 64, 4, 64)

    for (const wrong of [[23, 0], [23, 61], [24, 0], [24, 17], [25, 60], [25, 68], [26, 2], [29, 0]]) set(...wrong)
    assert.deepEqual(played(d, 36), note(4, 48))
    set(23, 1) // only the lowest key
    assert.deepEqual(played(d, 36), note(4, 48))
    assert.deepEqual(played(d, 37), note(0, 37))
    set(23, 60) // all but the highest one
    assert.deepEqual(played(d, 95), note(4, 107))
    assert.deepEqual(played(d, 96), note(0, 96))
    set(23, 24)

    // The key modes: velocity only below, then only above
    set(26, 0)
    assert.ok(d.during(() => d.play(59, 80))[2] < 60)
    assert.equal(d.during(() => d.play(60, 80))[2], 127)
    set(2, 0, 26, 1, 28, 30, 29, 90)
    assert.equal(d.during(() => d.play(59))[2], 90)
    assert.notEqual(d.during(() => d.play(60))[2], 30)
    set(2, 1)
    assert.equal(d.during(() => d.play(60))[2], 30)
    set(28, 127, 29, 127)

    // The same note from both parts on one channel: it ends with the last key
    set(24, 1)
    assert.deepEqual(d.during(() => {
        d.down(48)
        d.down(60)
        d.up(48)
        d.up(60)
    }), [0x90, 60, 127, 0x80, 60, 64, 0x90, 60, 127, 0x80, 60, 64])
    set(24, 5)

    // Changed while a key is held: it still ends on its own channel
    d.down(59)
    assert.deepEqual(d.during(() => {
        set(22, 0)
        d.up(59)
    }), [0x84, 71, 64])
    set(22, 1)
    assert.deepEqual(d.during(() => d.withShift(() => {})), [...PANIC, 0xb4, 123, 0])
    d.set(38) // the keys with SHIFT change the upper part
    assert.deepEqual(played(d, 59), note(4, 71))
    assert.deepEqual(played(d, 60), note(2, 60))

    d.run(2500)
    const restarted = device(d.mcu.flash)
    assert.deepEqual(played(restarted, 59), note(4, 71))
    assert.deepEqual(played(restarted, 60), note(2, 60))
})

test('switches, and lights that follow what the computer reports', () => {
    const d = device()
    const switches = [[PERC_ON, 66, 1], [PERC_SOFT, 70, 5], [PERC_FAST, 71, 7], [PERC_THIRD, 72, 6], [VIBRATO, 31, 9]]
    for (const [button, cc, lamp] of switches) {
        assert.deepEqual(d.during(() => d.press(button)), [0xb0, cc, 127])
        assert.ok(d.lit().includes(lamp))
        assert.deepEqual(d.during(() => d.press(button)), [0xb0, cc, 0])
        assert.ok(!d.lit().includes(lamp))
        assert.deepEqual(d.during(() => d.cc(1, cc, 127)), [])
        assert.ok(d.lit().includes(lamp))
    }
})

test('vibrato type', () => {
    const d = device(), sent = []
    assert.deepEqual(d.lit(), [UPPER, RING[5], TYPE_LAMP])
    for (let i = 0; i < 6; i++) {
        sent.push(d.during(() => d.press(TYPE))[2])
        assert.ok(d.lit().includes(RING[i]))
    }
    assert.deepEqual(sent, [0, 25, 51, 76, 102, 127])
})

test('drawbars and vibrato follow MANUAL', () => {
    const d = device()
    const moveAll = () => [2, 1, 0, 3, 5, 7, 6, 4, 8].map((channel) => d.during(() => {
        d.knobs[channel] = 4100 - d.knobs[channel]
        d.run(30)
    })[1])
    d.knobs.fill(1000)
    d.run(50)
    assert.deepEqual(moveAll(), [12, 13, 14, 15, 16, 17, 18, 19, 20])
    d.press(MANUAL)
    assert.ok(d.lit().includes(LOWER))
    assert.deepEqual(moveAll(), [21, 22, 23, 24, 25, 26, 27, 28, 29])
    assert.deepEqual(d.during(() => d.press(VIBRATO)), [0xb0, 30, 127])
    d.press(MANUAL)
    assert.ok(d.lit().includes(PEDALS))
    assert.deepEqual(moveAll().filter(Boolean), [33, 35])
    d.press(MANUAL)
    assert.ok(d.lit().includes(UPPER) && !d.lit().includes(VIBRATO_LAMP))
})

test('sliders reach both ends', () => {
    const d = device()
    for (const [channel, cc] of [[9, 11], [10, 91], [11, 7], [12, 76]])
        for (const [raw, value] of [[4085, 127], [12, 0]]) {
            const sent = d.during(() => {
                d.knobs[channel] = raw
                d.run(30)
            })
            // On the way there may be values in between
            const messages = Array.from({length: sent.length / 3}, (_, i) => sent.slice(i * 3, i * 3 + 3))
            assert.ok(messages.every(([status, number]) => status === 0xb0 && number === cc), `${sent}`)
            assert.equal(messages.at(-1)[2], value)
        }
})

test('rotary: click and hold', () => {
    const d = device()
    assert.deepEqual(d.during(() => d.press(ROTARY)), [0xb0, 1, 127])
    assert.deepEqual(d.during(() => d.press(ROTARY, 1100)), [0xb0, 1, 63])
    assert.deepEqual(d.during(() => d.press(ROTARY)), [0xb0, 1, 127])
})

test('lights: dimmed by the editor in two groups, rotary with and without animation, survives power off', () => {
    // On its single core the simulator dims less evenly than the device, so allow some difference
    const PERC = 1, near = (x, y) => Math.abs(x - y) < 0.1
    const d = device()
    // The rotary light has a pin of its own
    const rotary = (rig) => {
        const pin = rig.mcu.gpio[15], start = rig.ms
        let since = start, high = 0, on = pin.value === 1
        const count = () => {
            if (on) high += rig.ms - since
            since = rig.ms
            on = pin.value === 1
        }
        const stop = pin.addListener(count)
        rig.run(100)
        count()
        stop()
        return high / (rig.ms - start)
    }
    d.press(PERC_ON)
    let seen = d.measure(50)
    assert.ok(seen[UPPER] > 0.99 && seen[PERC] > 0.99, `${seen}`)
    d.sysex(0x11, [18, 50, 19, 20]) // to the eye, so a quarter and a 25th of the power
    d.run(20)
    seen = d.measure(100)
    assert.ok(near(seen[UPPER], 0.25) && seen[PERC] > 0.02 && seen[PERC] < 0.06 && seen[LOWER] === 0, `${seen}`)
    d.sysex(0x11, [18, 101])
    d.run(20)
    assert.ok(near(d.measure(100)[UPPER], 0.25))

    d.sysex(0x11, [17, 0, 19, 100])
    d.run(20)
    assert.ok(near(rotary(d), 0.25), 'slow')
    d.press(ROTARY)
    assert.ok(rotary(d) > 0.99, 'fast')
    d.press(ROTARY, 1100)
    assert.equal(rotary(d), 0, 'stopped')

    d.sysex(7, [1]) // in the debug view nothing is dimmed
    d.run(20)
    d.sysex(8, [UPPER, 127, 0])
    d.run(20)
    assert.ok(d.measure(50)[UPPER] > 0.99)
    d.sysex(7, [0])
    d.run(20)
    assert.ok(near(d.measure(100)[UPPER], 0.25))

    d.run(2500)
    const restarted = device(d.mcu.flash)
    assert.ok(near(restarted.measure(100)[UPPER], 0.25))
    assert.ok(near(rotary(restarted), 0.25))
})

test('rotary light: dimmed by the PWM hardware, in even pulses and fine steps', () => {
    const d = device()
    // The share of the time it is on, and how far the starts of its pulses are apart
    const pulses = () => {
        const pin = d.mcu.gpio[15], edges = []
        const stop = pin.addListener(() => edges.push([d.sim.clock.nanos / 1e6, pin.value === 1]))
        d.run(20)
        stop()
        const starts = edges.filter(([, on]) => on).map(([at]) => at), gaps = [], lengths = []
        starts.slice(1).forEach((at, i) => gaps.push(at - starts[i]))
        edges.slice(1).forEach(([at, on], i) => { if (!on && edges[i][1]) lengths.push(at - edges[i][0]) })
        return {gaps, share: lengths[0] / gaps[0]}
    }
    const shares = [20, 21, 22].map((percent) => {
        d.sysex(0x11, [17, 0, 19, percent]) // without the animation, slow = half as bright
        d.run(20)
        const {gaps, share} = pulses(), expected = (percent / 200) ** 2
        assert.ok(gaps.length > 30, `${gaps.length} pulses in 20 ms`)
        assert.ok(gaps.every((gap) => gap > 0.5 && gap < 0.55), `${gaps}`)
        assert.ok(Math.abs(share - expected) < 0.0005, `${share} instead of ${expected}`)
        return share
    })
    assert.ok(shares[0] < shares[1] && shares[1] < shares[2], `${shares}`)
})

// ---- Free assignments: control, control change (127 = off), channel (0 = control channel), mode ----
const [BY_CRUMAR, BY_TOGGLE, BY_MOMENTARY, OLD_CLICK] = [0, 1, 2, 3]
const [A_UPPER, A_LOWER, A_PEDALS, A_VOLUME, A_PERC_ON, A_VIB_UPPER, A_ROTARY, A_TYPE] =
    [0, 9, 18, 27, 30, 34, 36, 37]

const assign = (d, ...data) => {
    d.usb.length = 0
    d.sysex(0x13, data)
    d.run(20)
    const reply = d.replies().find((m) => m[4] === 0x52).slice(5, -1)
    return Object.fromEntries(Array.from({length: reply.length / 4}, (_, i) => [reply[i * 4], reply.slice(i * 4 + 1, i * 4 + 4)]))
}
const turn = (d, channel) => d.during(() => {
    d.knobs[channel] = d.knobs[channel] > 2000 ? 0 : 4095
    d.run(30)
})

test('assignments: what the panel says at first, wrong ones are ignored', () => {
    const d = device(), before = assign(d)
    assert.equal(Object.keys(before).length, 42)
    assert.deepEqual([before[A_UPPER], before[A_LOWER + 8], before[A_PEDALS + 1], before[A_PEDALS + 2]],
        [[12, 0, 0], [29, 0, 0], [35, 0, 0], [127, 0, 0]])
    const wrong = [[A_VOLUME, 120, 0, 0], [A_VOLUME, 7, 17, 0], [A_VOLUME, 7, 0, BY_TOGGLE], [A_PERC_ON, 66, 0, BY_CRUMAR],
        [38, 1, 0, 0], [A_ROTARY, 1, 0, 4], [42, 1, 0, 0]]
    assert.deepEqual(assign(d, ...wrong.flat()), before)
})

test('assignments: drawbars and knobs with their own control change and channel', () => {
    const d = device()
    assign(d, A_UPPER, 50, 0, 0, A_LOWER, 51, 7, 0, A_PEDALS + 8, 52, 0, 0, A_UPPER + 1, 127, 0, 0, A_VOLUME, 53, 16, 0)
    assert.deepEqual(turn(d, 2).slice(0, 2), [0xb0, 50])
    assert.deepEqual(turn(d, 1), [])
    assert.deepEqual(turn(d, 11).slice(0, 2), [0xbf, 53])
    d.press(MANUAL)
    assert.deepEqual(turn(d, 2).slice(0, 2), [0xb6, 51])
    d.press(MANUAL)
    assert.deepEqual(turn(d, 8).slice(0, 2), [0xb0, 52])
})

test('the control channel is not the one of the keyboard', () => {
    const d = device()
    d.set(VELOCITY_OFF)
    d.sysex(0x11, [20, 5])
    d.run(20)
    assert.deepEqual(d.during(() => d.play(60)), [0x90, 60, 127, 0x80, 60, 64])
    assert.deepEqual(d.during(() => d.press(PERC_ON)), [0xb4, 66, 127])
    assert.deepEqual(turn(d, 11).slice(0, 2), [0xb4, 7])
    assert.deepEqual(d.during(() => d.press(PROG_UP)), [0xc4, 1])
    assert.deepEqual(d.during(() => d.withShift(() => {})), PANIC) // belongs to the notes
    d.cc(1, 66, 0)
    d.run(20)
    assert.ok(d.lit().includes(1), 'wrong channel')
    d.cc(5, 66, 0)
    d.run(20)
    assert.ok(!d.lit().includes(1))
    d.set(36 + 2) // the shortcut sets both, like the original
    assert.deepEqual(d.during(() => d.press(PERC_ON)), [0xb2, 66, 127])
    assert.equal(d.during(() => d.play(60))[0], 0x92)
})

test('assignments: buttons as toggle and momentary', () => {
    const d = device()
    const all = [[PERC_ON, A_PERC_ON, 1], [VIBRATO, A_VIB_UPPER, VIBRATO_LAMP], [ROTARY, A_ROTARY], [TYPE, A_TYPE, TYPE_LAMP]]
    for (const [button, id, lamp] of all) {
        const lit = (expected) => lamp === undefined || assert.equal(d.lit().includes(lamp), expected)
        assign(d, id, 60, 3, BY_TOGGLE)
        assert.deepEqual(d.during(() => d.press(button)), [0xb2, 60, 127])
        lit(true)
        assert.deepEqual(d.during(() => d.press(button)), [0xb2, 60, 0])
        lit(false)
        assign(d, id, 60, 3, BY_MOMENTARY)
        assert.deepEqual(d.during(() => d.hold(button)), [0xb2, 60, 127])
        lit(true)
        assert.deepEqual(d.during(() => d.release(button)), [0xb2, 60, 0])
        lit(false)
        assert.deepEqual(assign(d, id, 60, 3, OLD_CLICK)[id], [60, 3, BY_MOMENTARY])
    }
    assert.ok(!d.lit().some((lamp) => RING.includes(lamp)), 'the ring belongs to the six types')
    assign(d, A_TYPE, 73, 0, BY_CRUMAR, A_ROTARY, 9, 0, BY_CRUMAR)
    assert.deepEqual(d.during(() => d.press(TYPE)), [0xb0, 73, 0])
    assert.deepEqual(d.during(() => d.press(ROTARY)), [0xb0, 9, 127])
})

test('assignments: a held button ends what it has started', () => {
    const d = device()
    assign(d, A_PERC_ON, 60, 3, BY_MOMENTARY)
    d.hold(PERC_ON)
    assign(d, A_PERC_ON, 61, 4, BY_TOGGLE)
    assert.deepEqual(d.during(() => d.release(PERC_ON)), [0xb2, 60, 0])
})

test('assignments survive power off, and older firmware had one channel for everything', () => {
    const d = device()
    d.set(40)
    assign(d, A_VOLUME, 53, 16, 0, A_ROTARY, 60, 0, OLD_CLICK)
    d.sysex(0x11, [20, 9])
    d.run(2600)
    const flash = d.mcu.flash.slice(), at = 960 * 1024
    const restarted = device(flash)
    assert.deepEqual(turn(restarted, 11).slice(0, 2), [0xbf, 53])
    assert.deepEqual(restarted.during(() => restarted.press(ROTARY)), [0xb8, 60, 127, 0xb8, 60, 0])

    // Cut off what was not there before
    const OLD_SIZE = 52, view = new DataView(flash.buffer, flash.byteOffset)
    let hash = 2166136261
    for (let i = 0; i < OLD_SIZE; i++) hash = Math.imul(hash ^ flash[at + 12 + i], 16777619) >>> 0
    view.setUint32(at + 4, OLD_SIZE, true)
    view.setUint32(at + 8, hash, true)
    flash.fill(0xff, at + 12 + OLD_SIZE, at + 256)
    const updated = device(flash)
    assert.deepEqual(updated.during(() => updated.press(PERC_ON)), [0xb4, 66, 127])
    assert.deepEqual(updated.during(() => updated.press(PROG_UP)), [0xc4, 1])
})

test('programs', () => {
    const d = device()
    assert.deepEqual(d.during(() => d.press(PROG_UP)), [0xc0, 1])
    assert.deepEqual(d.during(() => d.withShift(() => d.press(PROG_UP))), [...PANIC, 0xc0, 127])
    assert.deepEqual(d.during(() => d.withShift(() => d.press(PROG_DOWN))), [...PANIC, 0xc0, 0])
})

test('channel and mode survive power off, but are not saved while a note sounds', () => {
    const d = device(), saved = () => d.mcu.flash[960 * 1024] === 0x43
    d.set(40)
    d.set(VELOCITY_OFF)
    d.set(OCTAVE_UP)
    d.down(60)
    d.run(2500)
    assert.ok(!saved(), 'saved too early')
    d.up(60)
    d.run(100)
    assert.ok(saved(), 'nothing was saved')
    assert.deepEqual(d.during(() => d.play(60)), [0x94, 72, 127, 0x84, 72, 64])
    const restarted = device(d.mcu.flash)
    assert.deepEqual(restarted.during(() => restarted.play(60)), [0x94, 72, 127, 0x84, 72, 64])
})

test('the version: the device tells the same one that is in the file', () => {
    const d = device()
    d.usb.length = 0
    d.sysex(0x15)
    d.run(20)
    const answers = d.replies().filter((m) => m[4] === 0x53)
    assert.equal(answers.length, 1)
    const file = fs.readFileSync(BIN), name = Buffer.from('DK61 firmware\0'), start = file.indexOf(name) + name.length
    assert.equal(file.indexOf(name, start), -1)
    assert.deepEqual(answers[0].slice(5, -1), [...file.subarray(start, start + 3)])
})

test('presets: SHIFT and percussion load them, changes stay in their own one, all survive power off', () => {
    const PERCUSSION = [PERC_ON, PERC_SOFT, PERC_FAST, PERC_THIRD], LAMPS = [1, 5, 7, 6]
    const d = device()
    const load = (rig, number) => rig.during(() => rig.withShift(() => rig.press(PERCUSSION[number - 1])))
    const shown = (rig) => {
        rig.hold(SHIFT)
        const lamps = rig.lit().filter((lamp) => LAMPS.includes(lamp))
        rig.release(SHIFT)
        return lamps
    }
    const note = (channel, number) => [0x90 + channel, number, 127, 0x80 + channel, number, 64]
    const played = (rig) => rig.during(() => rig.play(60))
    d.press(PERC_SOFT) // its light belongs to the preset while SHIFT is held
    assert.deepEqual(shown(d), [LAMPS[0]])
    assert.ok(d.lit().includes(LAMPS[1]))

    d.set(40)
    d.set(VELOCITY_OFF)
    d.set(77) // transpose
    assign(d, A_VOLUME, 53, 0, 0)
    assert.deepEqual(played(d), note(4, 53))
    assert.deepEqual(load(d, 3), [0xb4, 123, 0]) // sends nothing but the silence of SHIFT. Not saved yet, so it has to happen now
    assert.deepEqual(shown(d), [LAMPS[2]])
    const sent = played(d) // never used, so it starts with the default settings
    assert.ok(sent[0] === 0x90 && sent[1] === 60 && sent[2] < 120, `${sent}`)
    assert.deepEqual(turn(d, 11).slice(0, 2), [0xb0, 7])

    d.set(VELOCITY_OFF)
    d.set(OCTAVE_UP)
    d.sysex(0x11, [22, 1, 24, 9, 18, 50])
    d.run(20)
    load(d, 1)
    assert.deepEqual(played(d), note(4, 53))
    assert.deepEqual(d.during(() => d.play(40))[0], 0x94) // no split here
    assert.ok(d.measure(50)[UPPER] > 0.99)
    assert.deepEqual(turn(d, 11).slice(0, 2), [0xb4, 53])
    load(d, 3)
    assert.deepEqual(played(d), note(0, 72))
    assert.deepEqual(d.during(() => d.play(40))[0], 0x98)

    d.run(2500)
    const restarted = device(d.mcu.flash)
    assert.deepEqual(shown(restarted), [LAMPS[2]])
    assert.deepEqual(played(restarted), note(0, 72))
    load(restarted, 1)
    assert.deepEqual(played(restarted), note(4, 53))
})

test('presets: the editor selects them', () => {
    const d = device()
    const select = (...data) => {
        d.usb.length = 0
        d.sysex(0x14, data)
        d.run(30)
        const [settings, assignments] = [0x50, 0x52].map((command) => d.replies().find((m) => m[4] === command))
        assert.equal(assignments.length, 5 + 42 * 4 + 1)
        return [settings.at(-2), settings[6]] // preset and channel
    }
    d.set(VELOCITY_OFF)
    d.set(40)
    d.down(60)
    // The key mode changes, which ends the note, on its own channel
    assert.deepEqual(d.during(() => assert.deepEqual(select(2), [2, 1])), [0x84, 60, 64])
    d.up(60)
    for (const wrong of [[0], [5], [127]]) assert.deepEqual(select(...wrong), [2, 1])
    d.sysex(0x11, [30, 1]) // is no setting that can be changed
    d.run(20)
    assert.deepEqual(select(2), [2, 1])
    assert.deepEqual(select(1), [1, 5])
})

test('the editor reads and changes the settings', () => {
    const d = device()
    const ask = (command, data) => {
        d.usb.length = 0
        d.sysex(command, data)
        d.run(20)
        return d.replies().map((m) => [m[4], ...m.slice(5, -1)])
    }
    assert.deepEqual(ask(0x10), [[0x50, 1, 1, 2, 0, 3, 64, 4, 64, ...VELOCITY]])
    assert.deepEqual(ask(0x11, [1, 3, 2, 1, 3, 64 - 2, 4, 64 + 1, 99, 5]), [[0x50, 1, 3, 2, 1, 3, 62, 4, 65, ...VELOCITY]])
    assert.ok(d.lit().includes(TRANSPOSE))
    assert.deepEqual(d.during(() => d.play(60)), [0x92, 70, 127, 0x82, 70, 64])
    assert.deepEqual(ask(0x11, [1, 0, 1, 17, 2, 6, 3, 72, 4, 60]), [[0x50, 1, 3, 2, 1, 3, 62, 4, 65, ...VELOCITY]]) // out of range

    // A note that sounds meanwhile is still ended correctly
    d.down(60)
    assert.deepEqual(d.during(() => {
        d.sysex(0x11, [1, 5, 3, 64])
        d.run(20)
        d.up(60)
    }), [0x82, 70, 64])
    d.set(40)
    assert.deepEqual(ask(0x10)[0].slice(0, 3), [0x50, 1, 5])
})

test('the editor changes the velocity curve, and it survives power off', () => {
    const d = device(), velocity = (rig, travel) => rig.during(() => rig.play(60, travel))[2]
    const all = [5, 1, 6, 20, 7, 80, 9, 25, 10, 102, 13, 60, 14, 40, 15, 80, 16, 25]
    d.usb.length = 0
    d.sysex(0x11, all)
    d.run(20)
    assert.deepEqual(d.replies().at(-1).slice(13, -25), all)
    for (const wrong of [[6, 101], [13, 4], [14, 101], [15, 96], [16, 0], [6, 80], [7, 127]]) {
        d.sysex(0x11, wrong)
        d.run(20)
        assert.deepEqual(d.replies().at(-1).slice(13, -25), all)
    }

    const seen = [1, 10, 50, 450].map((travel) => velocity(d, travel))
    seen.forEach((v, i) => assert.ok(Math.abs(v - [102, 66, 52, 25][i]) <= 3, `${seen}`))
    d.run(2500)
    const restarted = device(d.mcu.flash)
    assert.ok(Math.abs(velocity(restarted, 1) - 102) <= 2)
    restarted.sysex(0x11, [5, 0])
    restarted.run(20)
    assert.ok(velocity(restarted, 1) > 115)
})

test('the editor borrows the measured velocity: also for organ, never saved, and it ends by itself', () => {
    const d = device()
    const velocity = (rig, key = 60) => rig.during(() => rig.play(key, 80))[2]
    const send = (command, ...data) => {
        d.usb.length = 0
        d.sysex(command, data)
        d.run(20)
        return d.replies().map((m) => m.slice(4, -1))
    }
    send(0x11, 2, 1, 26, 1, 28, 100, 29, 90, 22, 1) // organ in both parts
    const before = send(0x10)
    const isOrgan = (rig = d) => assert.deepEqual([velocity(rig), velocity(rig, 40)], [100, 90])
    const isMeasured = () => assert.ok(velocity(d) < 60 && velocity(d, 40) < 60)
    isOrgan()
    send(0x16, 1)
    isMeasured()
    assert.deepEqual(send(0x10), before)
    send(0x11, 28, 101) // other changes do not end it
    send(0x11, 28, 100)
    isMeasured()
    send(0x16, 0)
    isOrgan()

    // A held note ends when it switches, in both directions, and the next one is normal again
    for (const on of [1, 0]) {
        d.down(60)
        assert.deepEqual(d.during(() => send(0x16, on)), [0x80, 60, 64])
        assert.deepEqual(d.during(() => d.up(60)), [])
    }
    isOrgan()

    // It lasts as long as it is repeated. Other messages do not count.
    send(0x16, 1)
    d.run(3000)
    send(0x16, 1)
    d.down(60)
    assert.deepEqual(d.during(() => d.run(3000)), []) // a repetition does not end notes
    d.up(60)
    isMeasured()
    const saved = d.mcu.flash.slice()
    send(0x10)
    d.run(2100)
    isOrgan()
    isOrgan(device(saved))
})

test('reports how fast a key was hit, but only while the editor asks', () => {
    const d = device()
    const reports = () => {
        d.usb.length = 0
        d.play(60, 30)
        return d.replies().filter((m) => m[4] === 0x51)
    }
    assert.deepEqual(reports(), [])
    d.sysex(0x10)
    d.run(20)
    const [[, , , , , key, a, b, c, velocity], ...more] = reports()
    assert.equal(more.length, 0)
    assert.equal(key, 60 - 36)
    assert.ok(Math.abs(a + b * 128 + c * 128 ** 2 - 30000) < 1500)
    assert.equal(velocity, d.during(() => d.play(60, 30))[2])
    d.set(VELOCITY_OFF)
    d.sysex(0x10)
    d.run(20)
    assert.deepEqual(reports().map((m) => m.slice(5, -1)), [[24, 0, 0, 0, 127]])
    d.run(2100)
    assert.deepEqual(reports(), [])
})

test('debug view: lamps by hand, raw data, playing goes on, SHIFT does nothing', () => {
    const d = device(), normal = d.lit()
    d.sysex(7, [1])
    d.run(50)
    assert.deepEqual(d.lit(), [])
    d.sysex(8, [3, 64, 0, 5, 127, 0])
    d.run(20)
    const seen = d.measure(100)
    assert.ok(Math.abs(seen[3] - 0.25) < 0.03 && seen[5] > 0.99, `${seen}`)
    assert.equal(d.during(() => d.withShift(() => d.play(40))).length, 6)

    // The rotary light turns along, but not while the editor has switched it off
    let flashes = 0
    const stop = d.mcu.gpio[15].addListener(() => flashes++)
    d.run(300)
    d.press(VIBRATO)
    d.press(VIBRATO)
    stop()
    assert.equal(flashes, 0)

    d.usb.length = 0
    d.knobs[4] = 1234
    d.hold(TYPE)
    d.keys[C4 - 9] = [1, 1]
    d.run(120)
    const raw = d.replies().filter((m) => m[4] === 0x47)
    assert.ok(raw.length >= 2 && raw.every((m) => m.length === 116))
    const data = raw.at(-1).slice(5)
    const number = (start, bytes) => data.slice(start, start + bytes).reduceRight((n, byte) => n * 128 + byte, 0)
    assert.equal(number(0, 3), 0xffff & ~(1 << TYPE))
    assert.equal(number(3 + 4 * 2, 2), 1234)
    const filtered = 3 + 26 + 32 + 10 + 4 * 3
    assert.equal(number(filtered, 2), Math.round((1234 - 32) / 4032 * 4095))
    assert.equal(number(filtered + 2, 1), Math.round((1234 - 32) / 4032 * 127))
    const column = (C4 - 9) % 8, row = Math.floor((C4 - 9) / 8)
    assert.equal(number(3 + 26 + column * 4, 4), (1 << row) | (1 << (row + 11)))

    d.keys[C4 - 9] = [0, 0]
    d.release(TYPE)
    d.press(TYPE)
    for (let i = 0; i < 4; i++) d.press(TYPE) // all six types once around
    d.run(5200) // the editor is gone
    assert.deepEqual(d.lit(), normal)
})
