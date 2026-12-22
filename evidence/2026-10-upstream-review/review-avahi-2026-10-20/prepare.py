from pathlib import Path

s = Path('build/review-publication-2026-10-20/run-restart.py').read_text()
s = s.replace("out = Path(__file__).resolve().parent/('restart-native-trace' if '--trace' in sys.argv else 'restart-native-verified')", "out = Path(__file__).resolve().parent/'continuous'")
s = s.replace("out.parent/'AROS-native'", "root/'build/review-publication-2026-10-20/AROS-native'")
s = s.replace("out.parent/'MDNSStopProbe'", "root/'build/review-publication-2026-10-20/MDNSStopProbe'")
s = s.replace("'-rpt'", "'-rp'")
s = s.replace('AROS Announce Test', 'AROS Avahi Continuous 20261020')
s = s.replace("str(out/'mdns.pcap')], check=True)", "str(out/'mdns.pcap'), 'AROS Avahi Continuous 20261020'], check=True)")
s = s.replace("print('Avahi observation (not a pass criterion):'", "assert len(added) >= 2 and len(removed) >= 2 and len(resolved) >= 2, '\\n'.join(lines)\nprint('PASS Avahi continuous discovery:'")
Path('build/review-avahi-2026-10-20/run-continuous.py').write_text(s)
