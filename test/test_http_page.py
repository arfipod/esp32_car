from pathlib import Path

CONTENT = Path("src/HttpJoystickServer.cpp").read_text(encoding="utf-8")


def test_text_is_english():
    # The main UI labels should be in English and not contain the previous Spanish strings.
    assert "Drive" in CONTENT
    assert "Turn" in CONTENT
    assert "Go to the calibration page" in CONTENT
    assert "Desplazamiento" not in CONTENT
    assert "Giro" not in CONTENT
    assert "calibración" not in CONTENT


def test_gamepad_support_present():
    assert "Connect Bluetooth controller" in CONTENT
    assert "gamepadconnected" in CONTENT
    assert "navigator.getGamepads" in CONTENT
    assert "Gamepad not supported in this browser" in CONTENT
    assert "Waiting for controller... Press a button then click connect." in CONTENT


def test_gamepad_control_logic_mentions_axes():
    # The controller support should map axes to forward/turn motion.
    assert "forwardAxis" in CONTENT
    assert "turnAxis" in CONTENT
    assert "applyDeadZone" in CONTENT
    assert "handleGamepadInput" in CONTENT


def test_knob_positions_reflect_current_values():
    # UI updates should move the knob elements based on the latest forward/turn values.
    assert "updateKnobPositions" in CONTENT
    assert "driveKnob.style.transform" in CONTENT
    assert "turnKnob.style.transform" in CONTENT
    assert "driveOffset" in CONTENT
    assert "turnOffset" in CONTENT
