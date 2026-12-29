// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 DosukaSOL and the PushFPS contributors. Part of PushFPS, a modified version of Veyra.
// RTX Video SR's 1:1 AI Deblur (upscaler "rtx-db", stored qualities 12..15) in the super-resolution
// editor, against the fixture bridge in QuickSmokeTests.cpp: it keeps the picture's size, so what
// belongs to enlarging is hidden, and its strength is the model's.
import QtQuick
import QtTest
import Veyra
Item {
    id: root
    width: 700; height: 900
    SrStageEditor { id: editor; width: 600; namePrefix: "t" }

    TestCase {
        name: "PushDeblur"
        when: windowShown
        property var caps
        function initTestCase() { caps = veyra.effectCapabilities }
        function init() {
            veyra.effectCapabilities = caps
            veyra.videoSrQuality = 2
            veyra.dualSrQuality = 2
            veyra.dualSrEnabled = false
            veyra.vsrStrength = 100
        }
        function cleanup() { init() }
        function child(name) {
            const c = findChild(editor, "t-" + name)
            verify(c !== null, name)
            return c
        }

        function test_what_enlarges_is_hidden() {
            const names = ["sr-target", "sr-output", "dual-sr-toggle"]
            for (const n of names) verify(child(n).visible, n + " belongs to the standard upscaler")
            for (const q of [12, 13, 14, 15]) {
                veyra.videoSrQuality = q
                verify(editor.deblur)
                for (const n of names) verify(!child(n).visible, n + " hidden for quality " + q)
                verify(child("sr-quality").visible, "its four levels stay")
                compare(child("sr-quality").current, String(q - 11))
            }
        }
        function test_level_is_stored_as_deblur() {
            veyra.videoSrQuality = 13
            child("sr-quality").picked("3")
            compare(veyra.videoSrQuality, 14)
        }
        function test_a_kept_second_pass_is_out_of_the_way_and_comes_back() {
            veyra.dualSrEnabled = true
            verify(child("dual-sr-panel").visible)
            veyra.videoSrQuality = 13
            verify(!child("dual-sr-panel").visible)
            veyra.videoSrQuality = 2
            verify(child("dual-sr-panel").visible)
        }
        function test_never_a_second_pass() {
            veyra.dualSrEnabled = true
            verify(veyra.srBackendChoices.some(o => o.id === "rtx-db"), "in the list of upscalers")
            const second = child("dual-sr-algorithm")
            verify(second.options.length > 0 && !second.options.some(o => o.id === "rtx-db"), "and not in the second pass's")
        }
        function test_model_strength() {
            const row = child("vsr-strength-row")
            veyra.videoSrQuality = 13
            verify(row.visible)
            compare(row.value, "100%")
            child("vsr-strength").moved(65)
            compare(veyra.vsrStrength, 65)
            veyra.videoSrQuality = 5
            verify(!row.visible, "FSR has no such model")
            veyra.videoSrQuality = 2
            verify(row.visible, "the other RTX models have it too")
            const none = Object.assign({}, caps)
            none.sr13 = {available: false, reason: "no file"}
            veyra.effectCapabilities = none
            verify(!row.visible, "not without NVIDIA's 1.8.3 model")
        }
    }
}
