from pathlib import Path
import subprocess
import time

work = Path(__file__).resolve().parent / 'interop'
def case(name, first, second, ours_log, other_log, check_close):
    with (work / (name + '-first.log')).open('w') as a, (work / (name + '-second.log')).open('w') as b:
        one = subprocess.Popen(['timeout', '8', *map(str, first)], stdout=a, stderr=subprocess.STDOUT)
        time.sleep(0.5)
        two = subprocess.Popen(['timeout', '5', *map(str, second)], stdout=b, stderr=subprocess.STDOUT)
        two.wait()
        one.wait()
    ours = (work / (name + '-' + ours_log + '.log')).read_text()
    other = (work / (name + '-' + other_log + '.log')).read_text()
    expected_midi = ['903c64', '803c40', 'b00764', 'f07d0102030405060708090af7']
    assert all('midi from=0 ' + m in ours for m in expected_midi), ours
    assert sum(s.startswith('midi ') for s in ours.splitlines()) == 4, ours
    for ump in ['20903c64', '20803c40', '20b00764', '30167d01 02030405', '30350607 08090a00']:
        assert 'ump ' + ump in other, other
    assert 'peer="NetUMP peer" id="netump-1"' in ours, ours
    assert check_close(ours, other), (ours, other)
    print('PASS NetUMP interoperability:', name, flush=True)

case('host', [work / 'netmidi2-peer', '5873', '--send'],
     [work / 'netump-peer', '5874', '127.0.0.1', '5873'], 'first', 'second',
     lambda ours, other: 'closed slot=0' in ours)
case('client', [work / 'netump-peer', '5883'],
     [work / 'netmidi2-peer', '5884', '127.0.0.1', '5883', '--send'], 'second', 'first',
     lambda ours, other: 'bye reason=1' in other)
