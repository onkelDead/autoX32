# Controller reference

This reference describes the controls currently mapped by autoX32 for the
X-Touch controller. Actions that need a selected track do nothing when there
is no selected track.

## Buttons

| Control | Action |
| --- | --- |
| **Play** | Toggles playback. |
| **Stop** | Stops playback and ends active recording; it also turns Cycle off. |
| **Cycle** | Toggles Ardour loop playback. Turning Cycle off also sends Stop. |
| **Start** | Outside Marker mode, locates to the active loop start. In Marker mode, sets the loop start to the current playhead position. |
| **End** | Outside Marker mode, locates to the active loop end. In Marker mode, sets the loop end to the current playhead position. |
| **Marker** | Short press toggles Marker mode. While active, Start and End set the loop boundaries. A long press currently has no action. |
| **F1** | Toggles Teach lock mode, which changes Teach from press-and-hold to press-to-toggle behavior. |
| **Teach** | With Teach unlocked, hold to enable Teach and release to disable it. With Teach locked, each press toggles Teach. Teach records incoming mixer changes and can create tracks. |
| **F2** | Cycles the jog wheel's playhead step size: coarse (15 seconds), medium (1 second), and fine (one 30-fps frame). |
| **F3** | Fits the main timeline to the active loop range. In the thin timeline window, centers its view on that range. |
| **F4** | See [F4 range controls](#f4-range-controls). |
| **F5** | No action is currently mapped. |
| **F6** | Short press saves the project. Hold for more than one second to request shutdown; service mode then stops and saves. |
| **BPM/Time** | Toggles the controller's BPM/time display mode. |
| **Master** | Toggles the Master indicator. No additional master-channel action is currently implemented. |
| **Select** | Clears the current track selection. In Drop mode, deletes the selected track instead. |
| **Mute** | With a track selected, toggles that track's mute state. With no track selected, toggles mute for automation playback. |
| **Rec** | Toggles recording for the selected track. |
| **Click** | Adds an automation point to the selected track at its current playhead position; it does not toggle a metronome. |
| **Drop** | Toggles the shared delete mode, even with no track selected. While active, press Select or the encoder knob to delete the selected track, or press F4 to delete the selected stored range. A successful deletion exits the mode. Press Drop again to exit without deleting. |
| **Encoder knob press** | Normally has no action. In Drop mode, deletes the selected track. |

## Navigation and fader controls

| Control | Action |
| --- | --- |
| **Cursor Up / Down** | Selects the previous / next track. |
| **Left / Right** | Selects and applies the previous / next stored range, wrapping around at either end. |
| **Gain encoder rotation** | Also selects the previous / next track. |
| **Fader Prev / Next** | Moves to the previous / next automation point on the selected track and locates the playhead there. |
| **Jog wheel** | Normally moves the playhead backward / forward by the step size selected with F2. |
| **Center** | Toggles jog-wheel zoom mode. When enabled, the jog wheel zooms the timeline horizontally instead of moving the playhead. |
| **Scrub (hold)** | While held, the jog wheel zooms out / in instead of moving the playhead. |
| **Main fader** | Updates the selected track's stored fader value. While the track is recording, changes are sent to the mixer and recorded as automation. Moving the fader while Teach is active starts recording on the selected track if needed. |
| **Fader touch/release** | Marks the fader as touched; releasing it stops recording on the selected track if that track is recording. |

## F4 range controls

- **Short tap:** If no F4 range-selection window is active (or its two-second timer has expired), displays the currently selected range ID—or the first stored range if none is selected—and opens the range dialog. This preview does not apply the range.
- **Another short tap within two seconds:** Selects the next stored range and applies its loop boundaries. It does not seek the playhead or stop playback. Each tap restarts the two-second window.
- **After the window expires:** The next short tap displays the current range again and starts a new window instead of advancing.
- **Hold for more than one second:** Stores the current loop range with an automatically assigned ID. A duplicate range is ignored.
- **Drop mode:** A short press or long press deletes the currently selected stored range without confirmation, then exits Drop mode.

Open the range dialog with the toolbar's time icon or **Ctrl+R**. The dialog follows the current selection and normally closes two seconds after the last F4 tap. Use the keyboard **Up/Down** arrows to select another range; navigating this way keeps the dialog open. While the dialog is visible, press **F2** on the keyboard to rename the selected range inline; **Enter** commits and **Escape** cancels. Renaming also keeps the dialog open.

Use **Sort by start** in the dialog to order stored ranges by ascending start time; the current selection is preserved.

Clicking a range in the dialog applies its loop boundaries without seeking the
playhead or stopping playback.

## Mode notes

- In default jog mode, F2's three step sizes are approximately 15 seconds, 1 second, and one 30-fps frame.
- Wheel zoom mode (Center) takes precedence over the step size. Holding Scrub also switches the jog wheel to zoom behavior.
- Drop mode can be armed with or without a track selected. Clearing the selection disarms it; F4 deletes the selected stored range, while the encoder knob deletes the selected track.
