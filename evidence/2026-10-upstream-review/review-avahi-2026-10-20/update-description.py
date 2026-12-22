from pathlib import Path
import json
import re

root = Path(__file__).resolve().parent
result = json.loads((root/'final/result.json').read_text())
assert result['browser_alive_throughout']
assert result['events'].count('+') >= 2
assert result['events'].count('=') >= 2
assert result['events'].count('-') >= 2
pr = json.loads((root/'pr-current.json').read_text())
assert pr['head']['sha'] == '989227ceaca9d9f4b8d10caf59563a25479f265a'
body = pr['body']
start = body.index('Avahi compatibility needs follow-up:')
end = body.index('These tests use existing SDKs', start)
replacement = '''### Fresh Avahi interoperability (2026-10-20)

The configured instance is now verified by Avahi 0.8 in a continuous native
hosted run. A unique name per run prevents cached entries from satisfying the
test. The browser stays alive for the entire scenario, and the harness requires
two ordered add/resolve/remove cycles: initial late daemon startup, daemon
shutdown, restart and re-registration, then netmidid shutdown. Both resolutions
report the expected AROS address and control port (192.168.166.2:5004).

The earlier observation gap came from using `avahi-browse -t`, which exits
after its initial list before this test's late responder starts. The corrected
companion harness uses `-rp`, checks browser lifetime, and validates the
unique instance and event order. No AROS implementation change was needed.
The final run also verifies PTR/SRV/TXT/A and both TTL-zero withdrawals in the
packet capture, plus MIDI traffic by IP while mdnsd is initially absent.
Harness: `tools/review-netmidi-advertise-hosted.py` in the companion workspace.

'''
body = body[:start] + replacement + body[end:]
assert not re.search('claude|anthropic', body, re.I)
(root/'pr-update.json').write_text(json.dumps({'body': body}))
Path('docs/pr-drafts/netmidid-advertise.md').write_text(body)
print('Prepared updated validation for PR #1743')
