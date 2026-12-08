#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""CPU checks of the actual mailbox helper, with all hardware APIs stubbed."""
from pathlib import Path
import os,shutil,subprocess,tempfile
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[5]
source=(ROOT/'drivers/soc/apple/mailbox.c').read_text()
start=source.index('static bool apple_mbox_polled_idle(')
end=source.index('EXPORT_SYMBOL_GPL(apple_mbox_polled_release);',start)
helper=source[start:end+len('EXPORT_SYMBOL_GPL(apple_mbox_polled_release);')]
with tempfile.TemporaryDirectory(prefix='apple-mbox-m5-') as d:
    out=Path(d);(out/'mailbox-polled.inc').write_text(helper+'\n')
    shutil.copy2(HERE/'test_provider.c',out/'test_provider.c')
    binary=out/'test_provider'
    subprocess.run([os.environ.get('CC','cc'),'-std=gnu11','-O1','-g',
        '-Wall','-Wextra','-Werror','-fsanitize=address,undefined',
        '-fno-omit-frame-pointer',str(out/'test_provider.c'),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
print('Actual M5 mailbox helper CPU checks passed; no target access')
