#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Run actual provider policy/helper code against inert CPU stubs only.

Production implementation is extracted into a temporary directory, rather than
duplicated as a second implementation. No target access, module load or DMA.
"""
from pathlib import Path
import os,shutil,subprocess,tempfile
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[5]
source=(ROOT/'drivers/iommu/apple-dart.c').read_text()
api=(ROOT/'include/linux/soc/apple/dart.h').read_text()
policy=source[source.index('#ifndef OWN_DART_POLICY_H'):]
policy=policy[:policy.index('\n#endif')+len('\n#endif')]
start=source.index('struct apple_dart_m5_extra {')
end=source.index('EXPORT_SYMBOL_GPL(apple_dart_m5_test_add_buffer);',start)
helper=source[start:end+len('EXPORT_SYMBOL_GPL(apple_dart_m5_test_add_buffer);')]
api=api[api.index('/* Deliberately test-specific.'):api.rindex('\n#endif')]
with tempfile.TemporaryDirectory(prefix='apple-dart-m5-') as d:
    out=Path(d)
    for name,body in [('policy.h',policy),('dart-test.inc',helper),('dart-test-api.h',api)]:
        (out/name).write_text(body+'\n')
    for name in ['test_policy.c','test_provider.c']:
        shutil.copy2(HERE/name,out/name)
        binary=out/name[:-2]
        subprocess.run([os.environ.get('CC','cc'),'-std=gnu11','-O1','-g',
            '-Wall','-Wextra','-Werror','-fsanitize=address,undefined',
            '-fno-omit-frame-pointer',str(out/name),'-o',str(binary)],check=True)
        subprocess.run([str(binary)],check=True)
print('Actual M5 DART provider policy/helper CPU checks passed; no hardware qualification')
