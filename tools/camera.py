"""Reproduce the 211646 RAM build using the original printer5 C drivers."""
import shutil, subprocess
from pathlib import Path
from tarfile import open as taropen
HERE=Path(__file__).resolve().parent
LIB=HERE.parent
VPC='9dde1701fa7e144fde5254ec4388d080da4fa6c8'
SDK='a396dfd4a62efc006aa660777f4d748faaa67876'
USB='801a93b179978d8b2c8442c2482237bbf9710613'
def export(repo,commit,target,*paths):
    target.mkdir(parents=True,exist_ok=True)
    with subprocess.Popen(['git','-C',repo,'archive',commit,*paths],stdout=subprocess.PIPE) as p:
        with taropen(mode='r|',fileobj=p.stdout) as t:
            t.extractall(target,filter='data')
        if p.wait():raise RuntimeError('Missing upstream revision '+commit)
def stage(root,OUT,headers,stream=False,core=None):
    sdk=root/'appotech-sdk'
    export(root,VPC,OUT,'printer5','dumps/stock-flash.bin','rust-sdk/pd1000/pd1000.ld')
    export(sdk,SDK,OUT/'appotech-sdk','boards','src','include','tools','third_party/fatfs')
    export(sdk/'third_party/tinyusb',USB,OUT/'appotech-sdk/third_party/tinyusb','src')
    app=OUT/'printer5'
    # Apply only to the clean export. Never edit the user's upstream checkout.
    subprocess.run(['patch','-p1','-F0','-f','-i',str(LIB/'driver'/'indexed.patch')],
                   cwd=OUT/'appotech-sdk',check=True)
    for change in ('continuous.patch','stream.patch'):
        subprocess.run(['patch','-p1','-F0','-f','-i',str(LIB/'driver'/change)],cwd=app,check=True)
    for header in headers:
        shutil.copyfile(header,app/header.name)
    for header in (LIB/'include').glob('*.h'):
        shutil.copyfile(header,app/header.name)
    if core:
        for header in [*core.glob('*.h'),core/'hunt.c']:
            if header.name not in ('lcd.h','glyphs.h'):
                shutil.copyfile(header,app/header.name)
        # Keep the game's HUD but draw it with the same primitives as the others.
        hud=(core/'lcd.h').read_text()
        (app/'hud.h').write_text('#include "hunt.h"\n#include "lcd.h"\n'+hud[hud.index('static void reticle'):hud.rindex('#endif')])
        game=app/'game.h'
        game.write_text(game.read_text().replace('#include "lcd.h"','#include "hud.h"'))
    # Retain the sensor startup, frame scheduling, capture and guarded boot
    # directly from printer5. Cut the demo menu and its photograph preview.
    s=(app/'main.c').read_text()
    boot=s[s.index('int main(void)'):s.index('    pst_snapshot(&ready);')]
    if stream:
        # Pad the two capture allocations for one 20-view mask each. DMA still
        # sees exactly FRAME_BYTES and both destinations stay 32-byte aligned.
        assert s.count('frame[2][FRAME_BYTES]')==1
        s=s.replace('frame[2][FRAME_BYTES]', 'frame[2][119040]')
        s=s[:s.index('static int photo_wait_frame(')]
    else:
        s=s[:s.index('    const uint32_t t0 = apx_ticks();\n    photo_make_print_buffer')]
        s+='    photo_ok = 1; state = FROZEN;\n}\n'
    s=s.replace('    apx_buttons_poll();','    uint32_t t = apx_ticks(); do { apx_buttons_poll(); } while (apx_ticks()-t<4);')
    s=s[:s.index('            char line[64];',s.index('static void preview_poll'))]+s[s.index('            pending = (int)done;'):]
    s=s.replace('static void preview_poll(void)', 'static int game_frame(const uint8_t *);\nstatic void preview_poll(void)')
    s=s.replace('!display_send(frame[pending])','!game_frame(frame[pending])')
    s=s.replace('PRINTER5: main','PANORAMA: main' if stream else 'PD1000: main')
    s=s.replace('static unsigned photo_lo, photo_hi;','')
    s=s.replace('static void poll(void) {', '#include "lamp.h"\nstatic void poll(void) {\n    lamp_check();')
    if stream:
        # Remove legacy full-frame output buffers and their unused display function.
        s=s[:s.index('uint8_t photo_frame[')]+s[s.index('\n',s.index('uint8_t print_buffer[')):]
        s=s[:s.index('/* The print buffer on the screen')]+s[s.index('/* ----',s.index('static void photo_show(')):]
        boot=boot.replace('PRINTER5: main','PANORAMA: main')
        boot=boot.replace('; photo capture at %08lx, print buffer at %08lx (%u x %u)','; streaming printer')
        boot=boot.replace(', (unsigned long)(uintptr_t)photo_frame, (unsigned long)(uintptr_t)print_buffer, PHOTO_PRINT_W, PHOTO_PRINT_H','')
        assert 'print_buffer' not in s+boot and 'photo_frame' not in s+boot
        # Keep the SDK's diagnostic text pages in the existing low RAM scratch
        # window, leaving runtime space for the preview. No change to DMA buffers.
        assert s.count('static char page[PAGES][6000];')==1
        s=s.replace('static char page[PAGES][6000];',
                    'static char page[PAGES][6000] __attribute__((section(".large_buffer"),aligned(32)));')
    else:
        s=s.replace('print_buffer[PST_DOTS * PHOTO_PRINT_W] __attribute__((section(".screen_buffer")','print_buffer[PST_DOTS * 736u] __attribute__((section(".jpeg_buffer")')
        boot=boot.replace('PRINTER5: main','PD1000: main').replace('print_buffer, PHOTO_PRINT_W, PHOTO_PRINT_H','print_buffer, (unsigned)SLIP_WIDTH, PHOTO_PRINT_H')
    s='#define PC_RUNTIME 1\n#include "controls.h"\n'+s.replace('POWER_OFF_MS 3000u','POWER_OFF_MS PC_HOLD_MS').replace('POWER held 3 s','POWER held 1.5 s')
    boot=boot.replace('        sensor_start(0);','        game_init();\n        sensor_start(0);')
    (app/'main.c').write_text(s+'\n#include "game.h"\n'+boot+'    game_loop(!bad && !aborted);\n}\n')
    ld=(OUT/'rust-sdk/pd1000/pd1000.ld').read_text()
    ld=ld.replace('*libvpc_pd1000.a:*','*hunt.o')
    if core:ld=ld.replace('*usb_all.o(.bss', '*hunt.o(.bss .bss.* COMMON) *usb_all.o(.bss')
    (app/'printer5.ld').write_text(ld)
    m=(app/'Makefile').read_text().replace('printer5.','pd1000.').replace('pd1000.ld','printer5.ld')
    m=m.replace('adc.c boot_marks.c','adc.c audio.c boot_marks.c').replace('$(BUILD)/sdk/adc.o\n','$(BUILD)/sdk/adc.o $(BUILD)/sdk/audio.o\n')
    m=m.replace('stock_loops.S printer_stock.h','stock_loops.S $(sort $(wildcard *.h)) printer_stock.h')
    m+='\n$(BUILD)/app/main.o: EXTRA_FILE_CFLAGS := -Wno-unused-function -Wno-unused-variable\n'
    if core:m=m.replace('photo.c stubs.c','photo.c stubs.c hunt.c')
    (app/'Makefile').write_text(m)
    return app
