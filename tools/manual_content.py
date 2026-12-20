# The Diode 77 user manual. Run by tools/make_docs.py (it supplies Paragraph, Spacer, table, chapter, img, styles, mm, VERSION).
# Pictures: docs/manual/*.png, rendered by the plug-in's own editor (tools/snapshot.cpp) - in colour.

def keys(*rows): return table(rows, [42 * mm, 128 * mm])

from reportlab.platypus import PageBreak
story = [
    Spacer(1, 1), PageBreak(),   # page 1 is the cover, drawn by cover() below

    chapter('Introduction',
        Paragraph('Diode 77 by Transistor Labs recreates the Korg KPR-77 Programmable Rhythm composer of 1983. Its eight instruments - bass drum, snare drum, '
                  'low and high tom, hand clap, closed and open hi-hat and cymbal - are modelled part by part on the original voice circuits and tuned against '
                  'recordings of a real KPR-77. Every hit is played live by the circuit, so no two hits are exactly the same.', B),
        Paragraph('The panel works like the original: 48 patterns in groups A, B and C, real-time and step writing, combinations, six songs with repeats, '
                  'and the LCD that shows the pattern. Diode 77 adds a sound page with 26 sound parameters, parameter locks per step, '
                  'separate outputs and sync to your host.', B)),

    chapter('System requirements', table([['', 'Requirement'],
        ['macOS', 'macOS 10.13 or later on Intel, macOS 11 or later on Apple silicon (for example macOS 12 Monterey). Audio Unit, VST3 and standalone application.'],
        ['Windows', 'Windows 10 or 11, 64-bit. VST3 and standalone application.'],
        ['Linux', 'x86-64 with ALSA or JACK. VST3, LV2 and standalone application.'],
        ['Host', 'Any host that loads instrument plug-ins, for example Ableton Live, Logic Pro, Bitwig Studio, Reaper or FL Studio.'],
        ['Processor', 'The circuits run sample by sample. A recent multi-core processor is recommended for busy patterns.'],
        ['Screen', 'The window opens at 1272 x 508 and can be resized from 954 x 381 up to 2544 x 1017.']], [28 * mm, 142 * mm])),

    chapter('Installation',
        Paragraph(f'<b>macOS:</b> open Diode77-{VERSION}-macOS.pkg and follow the installer. It installs the Audio Unit, the VST3 and the standalone application. '
                  'If you only want one format, the AU and VST3 zip files contain the plug-in alone: copy Diode 77.component to /Library/Audio/Plug-Ins/Components, '
                  'or Diode 77.vst3 to /Library/Audio/Plug-Ins/VST3.', B),
        Paragraph('<b>Windows:</b> run the Setup .exe. <b>Linux:</b> unpack the .tar.gz and copy the plug-ins to ~/.vst3 and ~/.lv2.', B),
        Paragraph('Then rescan the plug-ins in your host if it does not find Diode 77 on its own. It is listed as <b>Diode 77</b> by <b>Transistor Labs</b>.', B)),

    chapter('macOS security warning',
        Paragraph('The macOS installer is not notarised by Apple, so the first time you open it macOS says it cannot check it for malicious software. To install it:', B),
        Paragraph(f'1. Double-click the .pkg. When the warning appears, click <b>Done</b> (or OK).<br/>2. Open <b>System Settings &gt; Privacy &amp; Security</b>.<br/>'
                  f'3. Scroll down to the message about Diode77-{VERSION}-macOS.pkg and click <b>Open Anyway</b>, then confirm with your password.<br/>'
                  '4. The installer opens normally. You only need to do this once for each installer.', B),
        Paragraph('On older macOS versions you can also Control-click (right-click) the .pkg, choose <b>Open</b> and confirm.', B)),

    img('manual/overview.png'), Spacer(1, 2),
    chapter('The panel at a glance', Paragraph('The numbers refer to the picture above.', B),
        table([['', 'Control', 'What it does'],
               ['1', 'LCD', 'Shows the pattern as step bars, and a readout with the pattern, instrument, values and messages.'],
               ['2', 'LIGHT / LOCK / METRO', 'LCD backlight; parameter-lock mode; metronome on or off (WRITE mode). A red lamp shows a button is on.'],
               ['3', 'LEDs', 'The LED on the MODE box flashes with the beat. The LED on the TEMPO box lights in WRITE mode and when MIDI notes come in.'],
               ['4', 'MODE', 'WRITE (write patterns), TRAIN (the keys play their sounds), PLAY (choose and play patterns and songs).'],
               ['5', 'EDIT SOUND', 'FADERS: the level faders. SOUND: the sound page with the knobs of one instrument slides over the faders.'],
               ['6', 'TEMPO', 'The tempo when Diode 77 runs on its own (40 to 250 BPM). When the host plays, its tempo is used.'],
               ['7', 'Faders', 'Levels of the metronome, the accent and the instruments.'],
               ['8', 'VOLUME', 'Overall level.'],
               ['9', 'Logo', 'Click TRANSISTOR LABS for the About window.'],
               ['10', 'Keys 1-16', 'Instruments (WRITE and TRAIN), pattern numbers (PLAY), functions after FUNC SET.'],
               ['11', 'FUNC SET', 'The next key does its function (length, steps per beat, flam and more).'],
               ['12', 'A / B / C', 'Pattern groups. Each group has 16 patterns.'],
               ['13', 'CHAIN I / II', 'Songs: three groups x two chains = six songs.'],
               ['14', 'BASIC', 'Back to single patterns; combinations (CMBN); instrument view in WRITE mode.'],
               ['15', 'CHAIN WRITE, STEP DOWN, STEP UP', 'Write song bars; erase; move the step cursor.'],
               ['16', 'D.C. / D.S.', 'Jumps while playing; BAR SELECT (D.C.) while stopped.'],
               ['17', 'START/STOP', 'Runs and stops the sequencer on its own tempo.']], [8 * mm, 42 * mm, 120 * mm])),

    chapter('Quick start',
        Paragraph('<b>1. Hear the sounds.</b> A new Diode 77 starts with MODE at <b>TRAIN</b>: click the keys and they play their instruments '
                  '(the strips between the key rows show which key plays what). MIDI notes play them too.', B),
        Paragraph('<b>2. Write a beat.</b> Set MODE to <b>WRITE</b>. The LCD shows pattern A-01 and a blinking cursor under step 1. Press key 9 (BASS DRUM): '
                  'the hit goes on the cursor step and the cursor moves on. Press STEP UP to skip steps, STEP DOWN to go back. '
                  'Or press START/STOP (or play in your host) and tap the keys in time: the hits go to the nearest step.', B),
        Paragraph('<b>3. Play it.</b> Set MODE to <b>PLAY</b> and press START/STOP, or start your host. Keys 1-16 choose the next pattern.', B)),

    chapter('MODE: WRITE, TRAIN and PLAY', table([['Position', 'Keys 1-16', 'Sequencer'],
        ['WRITE', 'Play their instruments and write them into the selected pattern (keys 1 and 2: ACCENT).', 'Runs with the metronome if METRO is on. STEP UP / STEP DOWN move the cursor.'],
        ['TRAIN', 'Play their instruments only. Nothing is written and the pattern does not change.', 'Can run, so you can play along with a pattern.'],
        ['PLAY', 'Choose the pattern number in the selected group.', 'Plays patterns, combinations and songs.']], [22 * mm, 80 * mm, 68 * mm]),
        Spacer(1, 4), img('manual/mode_tempo.png', 110 * mm)),

    chapter('The LCD',
        img('manual/lcd.png', 120 * mm), Spacer(1, 4),
        Paragraph('The 32 bars are the steps of the pattern, with the step numbers printed above and below. A short bar is a step, a tall bar is a hit, '
                  'and steps after the end of the pattern stay dark. In WRITE mode the bars show the instrument you played last (BASIC shows all of them); '
                  'in PLAY mode they show all instruments. While the sequencer runs, the playing step blinks; in WRITE mode the cursor is the blinking mark under a step.', B),
        Paragraph('The readout on the right shows the pattern (for example A-01) and, below, the length, the instrument, the next pattern (&gt;A-05), '
                  'or a message for a moment after a key press. The small indicators show WRITE, LOCK, CHAIN, CMBN and ACC (accent armed).', B),
        Paragraph('<b>LIGHT</b> turns on the amber backlight, like the lamp of the original.', B)),

    chapter('Playing from MIDI',
        Paragraph('Diode 77 plays MIDI notes on any channel (General MIDI drum map). Velocity 100 or more plays the hit accented. '
                  'The closed hi-hat cuts the open hi-hat short and the other way round, as they share one circuit on the KPR-77.', B),
        table([['Instrument', 'MIDI notes'], ['Bass drum (BD)', '35, 36 (B0, C1)'], ['Snare drum (SD)', '38, 40'], ['Low tom', '41, 43, 45'], ['High tom', '47, 48, 50'],
               ['Hand clap', '39'], ['Closed hi-hat', '42, 44'], ['Open hi-hat', '46'], ['Cymbal', '49, 51, 52, 55, 57'], ['Metronome click', '33, 37']], [60 * mm, 110 * mm]),
        Paragraph('Note names vary between hosts (C1 or C2 for note 36); the note numbers are always right.', S)),

    chapter('Faders, VOLUME and TEMPO',
        Paragraph('The seven faders are the KPR-77 level sliders: METRONOME, ACCENT, BD, SD, HH (both hi-hats), CYM/CLPS (cymbal and clap) and TOM (both toms). '
                  'ACCENT sets how much harder accented hits play. VOLUME sets the overall level. Double-click a fader or knob to return it to its default.', B),
        Paragraph('<b>TEMPO</b> sets the speed when Diode 77 runs on its own with START/STOP. When your host plays, Diode 77 follows its tempo and position, '
                  'also when the host loops or you move its playhead.', B)),

    chapter('Patterns',
        Paragraph('There are 48 patterns: groups A, B and C, each with patterns 1-16. Choose the group with <b>A</b>, <b>B</b> or <b>C</b> and, in PLAY mode, '
                  'the number with keys 1-16. While the sequencer runs, the new pattern starts when the current one ends (the LCD shows &gt;A-05 until then).', B),
        Paragraph('<b>Length:</b> FUNC SET, then key 1-8 = 4, 8, 12, 16, 20, 24, 28 or 32 steps. A new pattern has 16 steps.<br/>'
                  '<b>Steps per beat:</b> FUNC SET, then key 11-14 = 4, 6, 8 or 12 steps per beat (the note legends under the keys). 4 is sixteenth notes, '
                  '6 sixteenth triplets, 8 thirty-second notes, 12 thirty-second triplets.', B),
        Paragraph('Each pattern keeps its own length and steps per beat.', B)),

    chapter('Writing patterns',
        Paragraph('Set MODE to <b>WRITE</b> and choose the pattern with A / B / C (and keys 1-16 in PLAY mode before switching to WRITE). '
                  'The keys play the instruments shown on the strips: 1-2 ACCENT, 3 CYMBAL, 4 CLAP, 5-6 OPEN HH, 7-8 HIGH TOM, 9-10 BASS DRUM, '
                  '11-12 SNARE DRUM, 13-14 CLOSED HH, 15-16 LOW TOM.', B),
        Paragraph('<b>Step writing</b> (stopped): a key puts its instrument on the cursor step and the cursor moves to the next step. '
                  'STEP UP moves forward without writing, STEP DOWN goes back.', B),
        Paragraph('<b>Real-time writing</b> (running, with START/STOP or the host): tap the keys in time and each hit goes to the nearest step. '
                  'Press <b>METRO</b> for a metronome click on every beat, louder on the first beat of the bar; the METRONOME fader sets its level.', B),
        Paragraph('<b>Accent:</b> press key 1 or 2 so it stays down (ACC on the LCD): the hits you write now are accented. Press it again to stop.', B),
        Paragraph('<b>Erase:</b> CHAIN WRITE, then an instrument key erases that instrument\'s hit on the cursor step (while running: the whole instrument). '
                  'CHAIN WRITE, then key 1 or 2 erases the accents. CHAIN WRITE, then STEP DOWN (ALL INST) erases the whole pattern.', B),
        Paragraph('<b>View:</b> the LCD shows the instrument you played last. BASIC, then an instrument key shows that one; BASIC alone shows all instruments.', B)),

    chapter('FUNC SET', Paragraph('Press FUNC SET (it stays down and the LCD shows FUNC), then the key for the function. FUNC SET again cancels.', B),
        table([['FUNC SET +', 'Single patterns (BASIC)', 'Songs (CHAIN I / II selected)'],
               ['1-8', 'Pattern length 4-32 steps', 'WRITE: number of repeats (with 9: x1-x9)'],
               ['9', 'WRITE: parameter lock mode (like the LOCK button)', 'WRITE: number of repeats x9'],
               ['10', 'WRITE: remove all locks of the knob shown on the LCD', '-'],
               ['11-14', 'Steps per beat 4, 6, 8, 12', '14, WRITE: repeat start ||: at the selected bar'],
               ['15', 'Clap and cymbal play together, or share one slot like the original', 'WRITE: repeat end :|| at the selected bar'],
               ['16', 'Tom flam on / off', 'WRITE: the next bar written is the last one. PLAY: end with Fine or D.S.'],
               ['A / B / C', 'SAVE / LOAD TAPE / CHECK: no tape here (LCD: TAPE NONE)', '-']], [22 * mm, 74 * mm, 74 * mm])),

    chapter('Combinations (CMBN)',
        Paragraph('In PLAY mode, press <b>BASIC</b> and then two keys 1-16: the patterns from the first to the second play one after the other, in a loop. '
                  'CMBN lights on the LCD. While a combination plays, <b>D.C.</b> goes back to its first pattern and <b>D.S.</b> jumps to the next one at once. '
                  'Choosing a single pattern with keys 1-16 ends the combination.', B)),

    chapter('Songs (CHAIN I / CHAIN II)',
        Paragraph('Diode 77 has six songs: A, B and C, each with CHAIN I and CHAIN II (A1, A2 ... C2 on the LCD). A song has up to 64 bars; each bar is a pattern.', B),
        Paragraph('<b>Writing a song:</b> set MODE to WRITE, choose the group (A / B / C) and press CHAIN I or CHAIN II. For each bar, choose the pattern with '
                  'A / B / C and keys 1-16, then press <b>CHAIN WRITE</b>. Before writing the last bar, press FUNC SET + 16; writing again after that starts the song anew. '
                  'STEP DOWN removes the last bar.', B),
        Paragraph('<b>Repeats:</b> one section of the song can repeat 1 to 9 times. Choose its first bar with BAR SELECT (below) and press FUNC SET + 14 (||:), '
                  'choose its last bar and press FUNC SET + 15 (:||), then FUNC SET + a key 1-9 for the number of repeats.', B),
        Paragraph('<b>Playing a song:</b> in PLAY mode choose the group and press CHAIN I or II, then START/STOP or play in your host. '
                  'FUNC SET + 16 chooses the end: <b>Fine</b> plays the song once and stops; <b>D.S.</b> goes back to the repeat start (or the beginning) and plays on. '
                  'Keys 14, 15 and 16 show the repeat start, the repeat end and the last bar. <b>BASIC</b> returns to single patterns.', B),
        Paragraph('<b>BAR SELECT:</b> while stopped, press D.C., type the bar number with keys 1-10 (the corner numbers: 1-9, 0), and press D.C. again. '
                  'STEP UP / STEP DOWN change the number. Play starts from that bar.', B),
        Paragraph('<b>D.C. / D.S. while playing:</b> after the current bar, D.C. goes back to the beginning of the song and D.S. to the repeat start.', B)),

    chapter('The sound page (EDIT SOUND)',
        Paragraph('Set <b>EDIT SOUND</b> to SOUND and the sound page slides down over the faders. It shows the knobs of one instrument: choose it with its key in '
                  'WRITE or TRAIN mode, or with the arrows next to the title in any mode. Keys 1 and 2 show ACCENT and METAL. '
                  'The orange dot above each knob marks its default; double-click a knob to return to it. While you turn a knob, the LCD shows its value.', B),
        img('manual/sound_page.png', 120 * mm), Spacer(1, 4),
        table([['Page', 'Knobs (LCD values)'],
               ['BD', 'TUNE (Hz), DECAY (ms), ATTACK (soft thump to click)'],
               ['SD', 'TUNE (Hz), DECAY (ms), SNAPPY (snare wires, dB), SNAPPY DECAY'],
               ['LO TOM / HI TOM', 'TUNE (Hz), DECAY (ms), BEND (how far the pitch falls)'],
               ['CLAP', 'TONE, DECAY (burst, ms), REVERB (tail level, dB, fully left = off), REVERB DECAY (ms)'],
               ['CL HH / OP HH', 'DECAY (ms), TONE'],
               ['CYMBAL', 'HIT DECAY (the crash, ms), RING DECAY (the long ring), TONE'],
               ['ACC MT', 'ACCENT AMOUNT (dB), METAL TUNE (semitones; the metal oscillators of the hi-hats and the cymbal)']], [36 * mm, 134 * mm]),
        Paragraph('Decay times are to -40 dB. Values without a unit are on a 0-10 scale.', S)),

    chapter('Parameter locks',
        Paragraph('A parameter lock gives one step its own value for a sound knob: for example a higher BD TUNE on the last step of the bar. '
                  'A lock plays on steps where its instrument has a hit.', B),
        img('manual/lock_page.png', 120 * mm), Spacer(1, 4),
        Paragraph('<b>LOCK STEP:</b> press <b>LOCK</b> once (steady lamp). MODE goes to WRITE and the sound page opens as PARAMETER LOCK. Move the cursor with '
                  'STEP UP / STEP DOWN and turn a knob: that step is locked. The knob itself stays at its normal setting; an orange arc and pointer show the locked value. '
                  'Double-click the knob to remove the step\'s lock.', B),
        Paragraph('<b>LOCK LIVE:</b> press LOCK again (blinking lamp). While the pattern runs, turning a knob records onto the step playing at that moment, '
                  'and holding the knob writes its value onto every step that passes. Press LOCK a third time to leave.', B),
        Paragraph('In lock mode the LCD bars show the locks of one knob along the pattern (the shortest bar = no lock) and the readout shows the step and its value. '
                  'FUNC SET + 10 removes all locks of that knob. While a pattern plays, the orange rings on the sound page follow the locks of the playing step.', B)),

    chapter('Separate outputs',
        Paragraph('Besides the main stereo output, the AU and VST3 plug-in has seven mono outputs: BD, SD, Low Tom, High Tom, Clap, HH (closed and open) and Cymbal. '
                  'On each instrument\'s sound page, <b>OWN OUT</b> (top right) sends that instrument to its own output instead of the main mix. '
                  'The standalone application has the main output only.', B),
        Paragraph('<b>In Ableton Live:</b> create an audio track, set its <b>Audio From</b> to the Diode 77 track, choose the output (for example BD) in the box below, '
                  'and turn on OWN OUT on the BD sound page. If the outputs do not appear, remove Diode 77 from the track and load it again.', B)),

    chapter('Automation and saving',
        Paragraph('All faders and knobs, VOLUME, TEMPO, MODE, EDIT SOUND, LCD Light, Metronome, Clap + Cymbal and the seven Own Out switches can be automated '
                  'and mapped in your host. The knobs appear as BD Tune, SD Snappy and so on.', B),
        Paragraph('Everything is saved with your song (Live set, project): the 48 patterns with their locks, the six songs, the panel settings and the page '
                  'the sound page last showed.', B)),

    chapter('About window and version',
        Paragraph('The version number is printed at the bottom right of the LCD frame. Click <b>TRANSISTOR LABS</b> to open the About window with the version, '
                  'the store (ticcoross.gumroad.com) and the contact address (ticcoross@gmail.com).', B)),

    chapter('Licence',
        Paragraph('Diode 77 is free software: its source code is available under the GNU Affero General Public License v3. It includes the Lemus circuit engine, '
                  'by Lemus, under the same licence. Korg and KPR-77 are trademarks of their owner; Diode 77 is not affiliated with or endorsed by Korg.', B)),
]


def cover(c, d):
    """The cover: the dark panel colour, the Transistor Labs logo, the title, the panel and the version."""
    import math
    from reportlab.lib.colors import HexColor
    W, H = A4
    c.saveState()
    c.setFillColor(HexColor('#1e1e20')); c.rect(0, 0, W, H, stroke=0, fill=1)
    c.setFillColor(HexColor('#e8dcc0')); c.rect(0, 0, W, 34 * mm, stroke=0, fill=1)            # the cream lower deck
    c.setFillColor(HexColor('#1c2a4a')); c.rect(0, 34 * mm, W, 3 * mm, stroke=0, fill=1)       # navy strip
    # logo: hexagon with TR, and the wordmark
    cx, cy, r = 30 * mm, H - 34 * mm, 9 * mm
    c.setStrokeColor(HexColor('#e8662a')); c.setLineWidth(2.2)
    pts = [(cx + r * math.cos(math.radians(60 * i + 30)), cy + r * math.sin(math.radians(60 * i + 30))) for i in range(6)]
    pth = c.beginPath(); pth.moveTo(*pts[0])
    for p in pts[1:]: pth.lineTo(*p)
    pth.close(); c.drawPath(pth, stroke=1, fill=0)
    c.setFillColor(HexColor('#e8662a')); c.setFont('Helvetica-Bold', 15); c.drawCentredString(cx, cy - 5, 'TR')
    c.setFillColor(HexColor('#e8e2d2')); c.setFont('Helvetica-Bold', 17); c.drawString(cx + 14 * mm, cy - 6, 'TRANSISTOR LABS')
    # title
    c.setFillColor(HexColor('#e8662a')); c.setFont('Helvetica-Bold', 64); c.drawString(20 * mm, H - 82 * mm, 'DIODE 77')
    c.setFillColor(HexColor('#e8e2d2')); c.setFont('Helvetica-Bold', 17); c.drawString(21 * mm, H - 94 * mm, 'PROGRAMMABLE RHYTHM COMPOSER')
    c.setFillColor(HexColor('#b8a27a')); c.setFont('Helvetica', 13); c.drawString(21 * mm, H - 104 * mm, 'User manual')
    # the panel
    from reportlab.lib.utils import ImageReader
    ir = ImageReader(str(root / 'docs' / 'panel_faders.png')); iw, ih = ir.getSize()
    w = W - 30 * mm; h = w * ih / iw
    c.drawImage(ir, 15 * mm, H - 120 * mm - h, w, h)
    # version and store
    c.setFillColor(HexColor('#1e1e20')); c.setFont('Helvetica-Bold', 14); c.drawString(20 * mm, 20 * mm, f'Version {VERSION}')
    c.setFont('Helvetica', 10); c.drawString(20 * mm, 13 * mm, 'AU - VST3 - LV2 - Standalone    macOS - Windows - Linux')
    c.drawRightString(W - 20 * mm, 20 * mm, 'ticcoross.gumroad.com'); c.drawRightString(W - 20 * mm, 13 * mm, 'ticcoross@gmail.com')
    c.restoreState()
