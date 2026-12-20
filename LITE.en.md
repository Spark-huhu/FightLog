# FightLog v0.6.8-preview · User guide

[简体中文](LITE.md) · [Requirements and account risk](README.en.md)

In development builds, the top-left dot in the Windows notification area is white while idle, checking or finishing, red during capture, green when processing ends successfully (including all skipped), and yellow on errors or interruptions. Hover for details. REC starts at the first frame and resets per replay. The position includes skipped entries.

A subtle fist appears behind the timer. The waveform shows about six seconds of game audio peaks and warns after about five seconds of silence. Size in decimal MB refers to the current video file without the separate audio track during capture and to the final MP4 after saving. The folder shortcut is disabled during recording to keep the game focused. The Mac preview uses simulated values and opens the local Movies folder.

## Experimental automatic start

Sign into Steam, finish updates and use Simplified Chinese menus in a 16:9 borderless window. Enable both input histories and the frame meter, and disable looping and autoplay first. FightLog does not change these options or handle login, updates or agreements.

If the Chinese Inbox announcement appears during startup navigation, FightLog presses Esc once after verifying the back prompt. If the page stays open, stop with F12 and check diagnostics.

1. Select single or batch mode and click 全自动录制. FightLog reuses an open game or runs D:\GAME\steam.exe -applaunch 1364780, falling back to the registered Steam link.
2. It confirms the title once with F, opens the menu with Tab and can resume directly from the general menu. It presses D on Profile and retries D once if Profile stays selected for 12 consecutive frames. It waits for the CFN highlight before pressing F. Inside CFN, it checks the selected card after each D or A and confirms the replay card. It uses Q/E if needed and checks 我的回放 → 自己 and the first row before opening details and checking history.
3. Keep the game focused and leave the controls alone. Unexpected screens can time out or stop the task. F12 stops the task and leaves the game open. Supervise one entry first. Relaunch FightLog for another batch.

## Recording settings and controls

1. Use Simplified Chinese menus in 16:9. Bind F to confirm, Esc to back and W/A/S/D to navigate. Enable input histories and the frame meter in the game. Turn off replay looping and autoplay.
2. Run SF6Lite-v0.6.8-preview.exe with a compatible ffmpeg.exe alongside it or on PATH. For batches, select 连续录制 and adjust the count with − / + (1–99). Disable duplicate checks to record old entries again. Loop protection stays on. Skipped entries count toward this limit.
3. Start from Steam or the main menu. If a replay detail page is open, return to the main menu first.
4. Each new match goes to `E:\游戏录制\SF6`. FightLog selects 结束回放 (End Replay) after saving or returns from a duplicate with Esc. If more entries remain, it presses S and checks the selection before opening the next row. After the last entry it returns to the list and stops.
5. F10 saves the current clip and ends the batch. F12 stops early and tries to retain a partial clip. Switching away from the game during a batch also cancels it. Wait for MP4 finalization before closing the window.

## Local history

`SF6-history.dat` stores two grayscale crops of the replay ID and match time, the filename and file size. Each entry uses 552 bytes. Only automatically completed recordings are registered. Old builds, manual stops, timeouts, interruptions and failed exports are excluded. Moving, renaming, deleting or resizing an MP4 allows it to be recorded again. To reset history, close the app and rename the history file. Keep it private.

Visual matching can miss or falsely match entries after scaling, layout or time-zone changes. A repeated entry within a batch stops the loop. The next-row logic assumes that the selection stays on the previous entry after returning to the list. Reordering can lead to the wrong match.

## Troubleshooting

First try recording one match, restart and check two entries from the same starting point. Expect the first to be skipped and the next to be recorded. Inspect both audio and video. Keep the window message and `ffmpeg.log` for diagnosis. A match times out after roughly 14 minutes 50 seconds. Capture stops if no sound is detected within 25 seconds. Failed runs may leave temporary files.

The unsigned build may be blocked by Windows. Keep operating system protections enabled. Video uses H.264 NVENC with a 12 Mbps target and 18 Mbps peak setting. Stereo AAC runs at 192 kbps. Audio already mixed into the game output may be present.

## Diagnostics and recovery

Once the output directory is ready, each run creates a timestamped folder under `E:\游戏录制\SF6\FightLog-diagnostics`. Use 打开目录 to find it. Files stay local until you remove them.

- `session.log` records menu recognition, input dispatch results, pointer targets, retries and final status. Successful dispatch does not prove the game accepted an input.
- `retry.bmp`, `failure.bmp`, `stopped.bmp` and `limit.bmp` save the latest complete 320×180 grayscale game preview at retry, failure, interruption or recording limit respectively. No frame means no screenshot. Check for player names and replay IDs before sharing.
- If fresh previews keep arriving, each menu step can receive two extra eight-second waits. Only verified mouse targets can be repositioned, twice per step at most. On the CFN tile only, 16 consecutive unchanged selections allow one F retry. After S, 12 unchanged selections allow one Down fallback. A screen change cancels the retry. F12 stops the task after any current mux finishes.
