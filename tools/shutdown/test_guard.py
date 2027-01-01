from importlib.machinery import SourceFileLoader
from pathlib import Path
import unittest
from unittest.mock import patch, Mock

g = SourceFileLoader('guard', str(Path(__file__).with_name('uno-hold'))).load_module()


class GuardTests(unittest.TestCase):
    def test_sync_error(self):
        with patch.object(g, 'SYNC', return_value=-1), self.assertRaises(OSError):
            g.checked_sync('/')

    def test_log(self):
        for msg in [b'Buffer I/O error on dev mmcblk0p68', b'EXT4-fs error',
                    b'mmc0: timeout', b'JBD2: Detected IO errors', b'FAT-fs: corrupt']:
            m = object.__new__(g.Monitor)
            m.log, m.seq = 5, -1
            with patch.object(g.os, 'read', side_effect=[b'3,0,0,-;' + msg, BlockingIOError()]):
                with self.assertRaises(RuntimeError):
                    m.scan()

    def test_log_gap(self):
        m = object.__new__(g.Monitor)
        m.log, m.seq = 5, -1
        with patch.object(g.os, 'read', return_value=b'6,4,0,-;boot'), self.assertRaises(RuntimeError):
            m.scan()

    def test_mounts(self):
        m = object.__new__(g.Monitor)
        m.scan = Mock()
        m.devices = {'mmcblk0p68': '259:36'}
        root = ('/', '259:36', 'ext4', '/dev/mmcblk0p68', ['ro'], ['ro'])
        with patch.object(g.os, 'statvfs', return_value=Mock(f_flag=g.os.ST_RDONLY)):
            for count, swap, sup, expected in [('0','/dev/zram0','ro',True),
                                                ('0','/dev/mmcblk0p1','ro',False),
                                                ('0','/dev/zram0','rw',False),
                                                ('1','/dev/zram0','ro',None)]:
                with patch.object(g, 'mounts', return_value=[root[:-1]+([sup],)]), patch.object(
                        g, 'read_state', side_effect=[count, 'Filename\n'+swap]):
                    if expected is None:
                        with self.assertRaises(RuntimeError):
                            m.inspect()
                    else:
                        self.assertEqual(m.inspect(), expected)

    def test_transitions(self):
        with patch.object(g.os.path, 'ismount', return_value=False), patch.object(
                g.os, 'listdir', return_value=['mmcblk0']), patch.object(
                Path, 'write_text') as trigger, patch.object(g.time, 'sleep'):
            m = Mock()
            m.inspect.side_effect = [False, True, True]
            self.assertFalse(g.protect(m))
            trigger.assert_not_called()
            m.inspect.side_effect = [False, False, True, True]
            self.assertTrue(g.protect(m))
            trigger.assert_called_once_with('u')
            m.inspect.side_effect = None
            m.inspect.return_value = False
            with self.assertRaises(RuntimeError):
                g.protect(m)

    def test_packet(self):
        self.assertEqual(g.packet(72), b'\x94\x00\x2a\xa7q_power\x91\x48')



class Replies(unittest.TestCase):
    def test_router_fragments(self):
        sock = Mock()
        sock.recv.side_effect = [bytes([148]), bytes([1,42]), bytes([192,74])]
        self.assertEqual(g.reply(sock), bytes([148,1,42,192,74]))
        sock.recv.side_effect = [bytes([148]), b'']
        with self.assertRaisesRegex(RuntimeError, 'disconnected'):
            g.reply(sock)

    def test_ack(self):
        with patch.object(g.os, 'write', return_value=len(g.packet(80))), \
                patch.object(g.select, 'select', return_value=([1], [], [])), \
                patch.object(g.os, 'read', side_effect=[bytes([148,1]), bytes([42,192,80])]), \
                patch.object(g.time, 'sleep'):
            g.heartbeat(1,80)

    def test_period_and_deadline(self):
        for steady, period in [(False,.250),(True,.350)]:
            with patch.object(g.os,'write',return_value=13), \
                    patch.object(g.select,'select',return_value=([1],[],[])), \
                    patch.object(g.os,'read',return_value=bytes([148,1,42,192,80])), \
                    patch.object(g.time,'monotonic') as now, patch.object(g.time,'sleep') as sleep:
                now.side_effect = [0,0,.01,.01]
                g.heartbeat(1,80,steady)
                sleep.assert_called_once_with(period-.01)
                now.side_effect = [0,0,.251]
                with self.assertRaisesRegex(OSError,'timeout'):
                    g.heartbeat(1,80,steady)

    def test_live_reads(self):
        import tempfile
        with tempfile.TemporaryDirectory() as root:
            f = Path(root)/'state'
            for value in ['0', '1', 'x'*65537]:
                f.write_text(value)
                self.assertEqual(g.read_state(f), value)
            f.unlink()
            with self.assertRaises(FileNotFoundError):
                g.read_state(f)

    def test_bad_reply(self):
        with patch.object(g.os, 'write', return_value=len(g.packet(80))), \
                patch.object(g.select, 'select', return_value=([1], [], [])) as ready, \
                patch.object(g.os, 'read') as read:
            for read.return_value in (b'', bytes([148,1,42,192,81])):
                with self.assertRaises(OSError):
                    g.heartbeat(1,80)
            ready.return_value = ([],[],[])
            with self.assertRaisesRegex(OSError,'timeout'):
                g.heartbeat(1,80)


if __name__ == '__main__':
    unittest.main()
