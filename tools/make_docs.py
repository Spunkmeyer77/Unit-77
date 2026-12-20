#!/usr/bin/env python3
"""Builds docs/Diode77-History.pdf, and docs/Diode77-Manual.pdf with --manual (reportlab). Chapters never break across pages:
each one is kept together and moves to the next page whole when it doesn't fit in the space left."""
import re, pathlib
from reportlab.lib.pagesizes import A4
from reportlab.lib import colors
from reportlab.lib.units import mm
from reportlab.lib.styles import ParagraphStyle
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, Table, TableStyle, Image, KeepTogether
root = pathlib.Path(__file__).resolve().parents[1]
VERSION = re.search(r'project\(Diode77 VERSION ([0-9.]+)\)', (root / 'CMakeLists.txt').read_text()).group(1)
GOLD, ORANGE, INK, DIM = colors.HexColor('#b88a3a'), colors.HexColor('#e8662a'), colors.HexColor('#222222'), colors.HexColor('#666666')
H1 = ParagraphStyle('h1', fontName='Helvetica-Bold', fontSize=15, textColor=ORANGE, spaceBefore=10, spaceAfter=6)
B = ParagraphStyle('b', fontName='Helvetica', fontSize=10, leading=14, textColor=INK, spaceAfter=5)
S = ParagraphStyle('s', parent=B, fontSize=9, leading=12)
T = ParagraphStyle('t', fontName='Helvetica-Bold', fontSize=30, leading=36, textColor=INK, spaceAfter=4)
def table(rows, widths):
    t = Table([[Paragraph(c, S) for c in r] for r in rows], colWidths=widths, repeatRows=1)
    t.setStyle(TableStyle([('BACKGROUND', (0, 0), (-1, 0), colors.HexColor('#efe5cc')), ('GRID', (0, 0), (-1, -1), 0.4, colors.HexColor('#c9bfa6')),
                           ('VALIGN', (0, 0), (-1, -1), 'TOP'), ('TOPPADDING', (0, 0), (-1, -1), 3), ('BOTTOMPADDING', (0, 0), (-1, -1), 3)]))
    return t
def chapter(title, *items): return KeepTogether([Paragraph(title, H1), *items])
def page(c, d):
    c.saveState(); c.setFont('Helvetica', 8); c.setFillColor(DIM)
    c.drawString(18 * mm, 10 * mm, f'Diode 77 {VERSION} - Transistor Labs'); c.drawRightString(192 * mm, 10 * mm, str(d.page)); c.restoreState()
def img(name, w=170 * mm):
    p = root / 'docs' / name; im = Image(str(p)); r = im.imageHeight / im.imageWidth; im.drawWidth, im.drawHeight = w, w * r; return im

story = [Paragraph('DIODE 77', T), Paragraph(f'Programmable rhythm composer - engine preview - version {VERSION}', ParagraphStyle('sub', parent=B, textColor=GOLD, fontSize=12)),
         Spacer(1, 6), img('panel_faders.png'), Spacer(1, 4),
         chapter('About this preview',
            Paragraph('Diode 77 recreates the Korg KPR-77 Programmable Rhythmer. Its eight instruments are modelled part by part on the original '
                      'voice circuits and tuned against recordings of a real KPR-77, so every hit is played live by the circuit and no two hits are identical.', B),
            Paragraph('This preview is for listening to the sounds: you play them from MIDI notes or from the test pads. The KPR-77 front panel with its '
                      'LCD sequencer (48 patterns in groups A, B and C, chains, real-time and step writing) comes in the next versions.', B)),
         chapter('System requirements', table([['', 'Requirement'],
            ['macOS', 'macOS 10.13 or later (Intel or Apple silicon). Audio Unit, VST3 and standalone application.'],
            ['Windows', 'Windows 10 or 11, 64-bit. VST3 and standalone application.'],
            ['Linux', 'x86-64 with ALSA or JACK. VST3, LV2 and standalone application.'],
            ['Host', 'Any host that loads instrument plug-ins and sends them MIDI notes.'],
            ['Processor', 'The circuits run sample by sample. A recent multi-core processor is recommended for busy patterns.']], [28 * mm, 142 * mm])),
         chapter('Installation',
            Paragraph('<b>macOS:</b> open Diode77-%s-macOS.pkg and follow the installer. It installs the Audio Unit, the VST3 and the standalone application. '
                      '<b>Windows:</b> run the .exe installer. <b>Linux:</b> unpack the .tar.gz and copy the plug-ins to ~/.vst3 and ~/.lv2.' % VERSION, B)),
         chapter('macOS security warning',
            Paragraph('The macOS installer is not notarised by Apple, so the first time you open it macOS says it cannot check it for malicious software. To install it:', B),
            Paragraph('1. Double-click the .pkg; when the warning appears, click <b>Done</b> (or OK).<br/>2. Open <b>System Settings &gt; Privacy &amp; Security</b>.<br/>'
                      '3. Scroll down to the message about Diode77-%s-macOS.pkg and click <b>Open Anyway</b>, then confirm with your password.<br/>'
                      '4. The installer opens normally. You only need to do this once per installer.' % VERSION, B),
            Paragraph('On older macOS versions you can also Control-click (right-click) the .pkg, choose <b>Open</b> and confirm.', B)),
         chapter('Playing the instruments',
            Paragraph('Play MIDI notes (General MIDI drum map) or click the test pads. A note with velocity 100 or more is accented, as is a pad while the orange ACCENT pad is lit. '
                      'The closed hi-hat cuts the open hi-hat short and the other way round, as they share one circuit on the KPR-77.', B),
            table([['Instrument', 'MIDI notes'], ['Bass drum (BD)', '35, 36'], ['Snare drum (SD)', '38, 40'], ['Low tom', '41, 43, 45'], ['High tom', '47, 48, 50'],
                   ['Hand clap', '39'], ['Closed hi-hat', '42, 44'], ['Open hi-hat', '46'], ['Cymbal', '49, 51, 52, 55, 57'], ['Metronome', '33, 37']], [60 * mm, 110 * mm])),
         chapter('The faders',
            Paragraph('The seven faders are the KPR-77 level sliders. METRONOME, BD, SD, HH (both hi-hats), CYM/CLPS (cymbal and clap) and TOM (both toms) set '
                      'the level of their instruments. ACCENT sets how much harder accented hits play. VOLUME sets the overall level. Double-click a fader to return it to its default.', B),
            Paragraph('<b>CLAP + CYMBAL:</b> on the KPR-77 the clap and the cymbal share one slot, so a new hit of one stops the other. Tick this box to let them play together.', B)),
         chapter('The SOUND page',
            Paragraph('Press <b>SOUND</b> and the fader area shows the sound parameters of one instrument; choose it with the buttons along the top. '
                      'Each knob changes a part of that instrument\'s circuit. The centre position (orange dot) is the original KPR-77 sound; '
                      'double-click a knob to return to it. Press SOUND again to see the faders.', B),
            img('panel_sound.png', 150 * mm), Spacer(1, 4),
            table([['Instrument', 'Parameters'],
                   ['Bass drum', 'TUNE (pitch), DECAY (length), ATTACK (soft thump to clicky)'],
                   ['Snare drum', 'TUNE (body pitch), DECAY (body ring), SNAPPY (noise level), SNAPPY DECAY (noise length)'],
                   ['Low tom / High tom', 'TUNE, DECAY, BEND (how far the pitch falls during the hit)'],
                   ['Clap', 'TONE, DECAY (burst length), REVERB (tail level, fully left = off), REVERB DECAY'],
                   ['Closed hi-hat', 'DECAY, TONE'], ['Open hi-hat', 'DECAY, TONE'],
                   ['Cymbal', 'HIT DECAY (the crash), RING DECAY (the long ring), TONE (low/high balance)'],
                   ['Accent / Metal', 'ACCENT AMOUNT (trims the ACCENT fader), METAL TUNE (pitch of the metal oscillators shared by the hi-hats and the cymbal)']],
                  [40 * mm, 130 * mm])),
         chapter('About window and version',
            Paragraph('The version number is shown in the display at the top of the panel. Click <b>TRANSISTOR LABS</b> to open the About window with the version, '
                      'the store (ticcoross.gumroad.com) and the contact address (ticcoross@gmail.com).', B)),
         chapter('Licence',
            Paragraph('Diode 77 is free software: its source code is available under the GNU Affero General Public License v3 (it includes the Lemus circuit engine, '
                      'by Lemus, under the same licence). Korg and KPR-77 are trademarks of their owner; Diode 77 is not affiliated with or endorsed by Korg.', B))]
import sys
MAKE_MANUAL = '--manual' in sys.argv   # while the panel is still changing, only the update history is remade
doc = SimpleDocTemplate(str(root / 'docs' / 'Diode77-Manual.pdf'), pagesize=A4, leftMargin=18 * mm, rightMargin=18 * mm, topMargin=16 * mm, bottomMargin=18 * mm,
                        title='Diode 77 Manual', author='Transistor Labs')
if MAKE_MANUAL: doc.build(story, onFirstPage=page, onLaterPages=page)

hist = [Paragraph('DIODE 77', T), Paragraph('Update history', ParagraphStyle('sub2', parent=B, textColor=GOLD, fontSize=12)), Spacer(1, 6),
        chapter('Version 0.1.11',
            Paragraph('- Fixed: when the host looped back (for example Ableton Live with its loop on) or its playhead was moved back, the sequencer went silent '
                      'and a newly chosen pattern never started. It now carries on from the new position. The same goes for switching between the host clock and START/STOP.<br/>'
                      '- PLAY mode: keys 1-16 always choose patterns, also with EDIT SOUND on. On the sound page, the two arrows next to the title step through the instruments; '
                      'in WRITE mode the instrument keys still choose the page too.<br/>'
                      '- The orange ring of each sound knob follows the parameter locks while the pattern plays: on the sound page and in LOCK mode it shows the lock of the step '
                      'playing now (stopped, LOCK mode shows the cursor step). The knobs themselves still do not turn.<br/>'
                      '- MODE has three positions: WRITE, TRAIN and PLAY. TRAIN (training, as on the original) is where a new Diode 77 starts: keys 1-16 just play their sounds '
                      '(ACCENT keys arm the accent), nothing is written and the pattern does not change. The sequencer can run along in TRAIN.', B)),
        chapter('Version 0.1.10',
            Paragraph('- Narrower, taller fader caps, closer to the original ones.', B)),
        chapter('Version 0.1.9',
            Paragraph('- New panel, made from new photo-style parts: cream square keys, cream knobs with a dark skirt, golden fader caps, cream switch nubs, black buttons. '
                      'All labels are printed sharp on the panel. The window keeps its new proportions (2544 x 1017 at full size).<br/>'
                      '- The instrument strips between the key rows are separate, one per key pair, like the original (CYM / CLPS steps down in the middle).<br/>'
                      '- TEMPO and VOLUME sit in the centre of their wells; the sound page knobs are centred on their plate for 2, 3 or 4 knobs.', B)),
        chapter('Version 0.1.8',
            Paragraph('- Separate outputs: besides the main stereo output, the AU / VST3 plug-in has seven mono outputs - BD, SD, Low Tom, High Tom, Clap, HH (closed and open) and Cymbal.<br/>'
                      '- Each sound page (EDIT SOUND) has an OWN OUT button at the top right: when it is on (red lamp), that drum plays only on its own output and leaves the main mix. '
                      'The ACCENT / METAL page has none. The standalone app has the main output only.<br/>'
                      '- In Ableton Live: make an audio track, set its "Audio From" to the Diode 77 track, then choose the output (for example "BD") in the box below.', B)),
        chapter('Version 0.1.7',
            Paragraph('- LOCK mode: the knobs no longer turn when you move between steps or while the pattern plays. Each knob stays at its normal setting; '
                      'a lock shows as an orange arc from the normal setting to the locked value, with a pointer. Turning a knob moves the pointer, not the knob.<br/>'
                      '- The LOCK button now has two modes. Press it once: LOCK STEP (steady lamp) - turning a knob locks the cursor step, also while the pattern runs; '
                      'STEP UP / STEP DOWN move the cursor. Press it again: LOCK LIVE (blinking lamp) - while the pattern runs, turning a knob records onto the step '
                      'that is playing, and holding the knob keeps writing its value onto every step that passes. Press it a third time to leave. '
                      'The knob does not turn in either mode. FUNC SET + 9 does the same as the button.', B)),
        chapter('Version 0.1.6',
            Paragraph('- METRO button (under the LCD): the metronome in WRITE mode is now off unless METRO is on (a red lamp shows it). The METRONOME fader still sets its level.<br/>'
                      '- LOCK button (under the LCD): parameter-lock mode on / off, with a lamp. It switches MODE to WRITE if needed. FUNC SET + 9 still works too.<br/>'
                      '- Step writing works like the original: press an instrument key and the hit goes on the cursor step, and the cursor moves on to the next step '
                      '(STEP UP / STEP DOWN to skip or go back). CHAIN WRITE + an instrument key erases the hit at the cursor (while running: the whole instrument).<br/>'
                      '- With EDIT SOUND on, the instrument keys still write in WRITE mode (and choose the sound page); in PLAY mode they only play the sound.<br/>'
                      '- The sound page slides down over the faders when EDIT SOUND (or LOCK) is switched on, and back up when it is switched off; '
                      'choosing another instrument fades its knobs in. The help text at the bottom of the page is gone.', B)),
        chapter('Version 0.1.5',
            Paragraph('- EDIT SOUND: with the switch on SOUND, keys 1-16 only choose the instrument and play its sound; they no longer change the pattern or write. '
                      'The page you used last opens again with the song.<br/>'
                      '- Knob values on the LCD in real units: tune in Hz, decays in ms or s (time to -40 dB), snappy, reverb and accent in dB, metal tune in semitones; '
                      'the other knobs on a 0-10 scale. The values were measured through the sound engine.<br/>'
                      '- Parameter locks: in WRITE mode press FUNC SET + 9 (LOCK). The sound page opens with PARAMETER LOCK, and the LCD bars show the locked values '
                      'of a knob along the pattern (the shortest bar = no lock), with LOCK lit. Move to a step with STEP UP / STEP DOWN and turn a knob: '
                      'that step plays with that value. A locked knob has an orange ring; double-click it to remove the lock. '
                      'While the pattern runs, turning a knob locks the playing step. FUNC SET + 10 removes all the locks of the knob shown. '
                      'FUNC SET + 9 again leaves LOCK mode.<br/>'
                      '- Locks are saved with the song.<br/>'
                      '- The two LEDs are now small rectangular LEDs like the original, at the top-left of the MODE box (tempo) and of the TEMPO box (WRITE mode / MIDI in).', B)),
        chapter('Version 0.1.4',
            Paragraph('- Six songs: groups A, B, C x CHAIN I / CHAIN II (shown as A1, A2 ... C2 on the LCD), up to 64 bars each.<br/>'
                      '- Writing a song (WRITE mode): press A / B / C and CHAIN I or II, then for each bar choose the pattern (A / B / C + keys 1-16) and press CHAIN WRITE. '
                      'For the last bar press FUNC SET + 16 (Fine/D.S.) first. STEP DOWN removes the last bar.<br/>'
                      '- Repeat section: BAR SELECT (press D.C., type the bar with keys 1-10, press D.C. again), then FUNC SET + 14 (||:) for the start bar, '
                      'the same for the end bar with FUNC SET + 15 (:||), and FUNC SET + 1-9 for the number of repeats.<br/>'
                      '- Playing a song (PLAY mode): A / B / C + CHAIN I or II, START/STOP. FUNC SET + 16 chooses the end: Fine (plays once and stops) or D.S. (goes back to the repeat start, or the beginning). '
                      'BAR SELECT chooses the starting bar. Keys 14 / 15 / 16 show the repeat start, the repeat end and the last bar.<br/>'
                      '- D.C. while playing: a pattern restarts; a combination goes back to its first pattern; a song goes back to the beginning after the current bar.<br/>'
                      '- D.S. while playing: a combination jumps to its next pattern; a song jumps to the repeat start after the current bar.<br/>'
                      '- CMBN (PLAY mode): press BASIC, then two keys 1-16: the patterns from the first to the second loop in turn. CMBN shows on the LCD.<br/>'
                      '- WRITE mode: BASIC + an instrument key shows only that instrument on the LCD; BASIC alone shows all of them.<br/>'
                      '- Chains from 0.1.3 open as songs A1 and A2.', B)),
        chapter('Version 0.1.3',
            Paragraph('- The sequencer: 48 patterns (groups A, B, C, keys 1-16), up to 32 steps each, shown on the LCD.<br/>'
                      '- PLAY mode: keys 1-16 and A / B / C choose the pattern; while running, the new pattern starts when the current one ends.<br/>'
                      '- WRITE mode: the instrument keys write. Stopped: step writing at the LCD cursor (STEP UP / STEP DOWN move it, a key turns the hit on or off). '
                      'Running: tap the keys in time (real-time writing to the nearest step), with the metronome on each beat.<br/>'
                      '- ACCENT keys (1 / 2) arm the accent for the hits you write.<br/>'
                      '- CHAIN WRITE + instrument key erases that instrument; CHAIN WRITE + STEP DOWN (ALL INST) erases the pattern.<br/>'
                      '- FUNC SET + 1-8: pattern length 4-32 steps; FUNC SET + 11-14: steps per beat 4, 6, 8, 12; FUNC SET + 15: clap and cymbal together or shared; FUNC SET + 16: tom flam.<br/>'
                      '- CHAIN I / CHAIN II: chains of up to 64 patterns. In WRITE mode, choose a pattern and press CHAIN WRITE to add it; STEP DOWN removes the last one. BASIC returns to single patterns.<br/>'
                      '- START/STOP runs the sequencer at the TEMPO knob; when the host plays, the sequencer follows its tempo and position.<br/>'
                      '- Patterns and chains are saved with the song.<br/>'
                      '- Snare drum: SNAPPY now starts higher by default (more snare wires); double-click the knob to return to it. The orange dot above each sound knob marks its default.<br/>'
                      '- Not yet: D.C. / D.S. repeats, CMBN, tape functions.', B)),
        chapter('Version 0.1.2',
            Paragraph('- New photorealistic panel: knobs, faders, keys and switches like the original hardware, with Transistor Labs branding. The window can be resized.<br/>'
                      '- Live LCD: step bars with printed step scales, a segment readout for the pattern, instrument and parameter values, and WRITE / LOCK / CHAIN / CMBN / ACC indicators.<br/>'
                      '- LIGHT button: amber LCD backlight.<br/>'
                      '- Two LEDs: one flashes with the tempo, the other lights in WRITE mode or when MIDI notes come in.<br/>'
                      '- MODE switch (WRITE / PLAY) and TEMPO knob (used when the host is stopped).<br/>'
                      '- EDIT SOUND switch: the fader area shows the sound knobs of the instrument chosen with its key; ACCENT keys show accent amount and metal tune.<br/>'
                      '- The instrument keys play the sounds; ACCENT keys arm an accent.<br/>'
                      '- The test pads and the CLAP + CYMBAL box are gone; clap + cymbal comes back as a function of the sequencer.<br/>'
                      '- About window behind the logo, with links to the store and contact address.<br/>'
                      '- The sequencer keys on the right are not active yet.', B)),
        chapter('Version 0.1.1',
            Paragraph('- Cymbal: shorter hit and ring by default (the knobs\' centre positions); the knobs still reach the longer original lengths.<br/>'
                      '- Closed and open hi-hat: no faint metallic hum after the decay any more.<br/>'
                      '- Every instrument now fades out smoothly at the end of its hit and then stops, instead of stopping abruptly.', B)),
        chapter('Version 0.1.0 - engine preview',
            Paragraph('First release, for listening to the sounds.', B),
            Paragraph('- The eight KPR-77 instruments (bass drum, snare drum, low and high tom, hand clap, closed and open hi-hat, cymbal) modelled on the original voice circuits '
                      'and tuned against a real KPR-77, plus the metronome click.<br/>'
                      '- Played from MIDI notes (General MIDI drum map) and from test pads; velocity 100 or more accents.<br/>'
                      '- The seven KPR-77 level faders and VOLUME.<br/>- SOUND page with 26 sound parameters for the instruments, accent and metal oscillators.<br/>'
                      '- Clap and cymbal share one slot like the original, or play together (CLAP + CYMBAL).<br/>- About window; version shown on the panel.', B))]
SimpleDocTemplate(str(root / 'docs' / 'Diode77-History.pdf'), pagesize=A4, leftMargin=18 * mm, rightMargin=18 * mm, topMargin=16 * mm, bottomMargin=18 * mm,
                  title='Diode 77 Update History', author='Transistor Labs').build(hist, onFirstPage=page, onLaterPages=page)
print('docs ok', VERSION)
