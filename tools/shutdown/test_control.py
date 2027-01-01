from importlib.machinery import SourceFileLoader
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import Mock, patch, call

c = SourceFileLoader('controller', str(Path(__file__).with_name('off'))).load_module()
g = SourceFileLoader('guard2', str(Path(__file__).with_name('uno-hold'))).load_module()


class Control(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        for name, value in [('CONF', Path(tmp.name)/'override'), ('PENDING', Path(tmp.name)/'pending'),
                            ('ignore_signals', Mock()), ('call', Mock()), ('rpc', Mock()),
                            ('idle', Mock(return_value=True)), ('ctl', Mock()), ('time', Mock())]:
            p = patch.object(c, name, value)
            p.start()
            self.addCleanup(p.stop)
        c.ctl.side_effect = lambda *a: 'reset' if a[0]=='show' and not c.CONF.exists() else ''

    def test_recover(self):
        c.rpc.side_effect = [subprocess.TimeoutExpired('probe', 5)]*3 + ['OK']
        c.connect()
        c.ctl.assert_called_once_with('--no-block','restart',c.ROUTER)

    def test_missing(self):
        c.rpc.side_effect = subprocess.CalledProcessError(1,'probe')
        with self.assertRaises(subprocess.CalledProcessError):
            c.shutdown(False)
        self.assertEqual(c.rpc.call_count,10)
        self.assertEqual(c.ctl.call_count,1)
        self.assertFalse(c.CONF.exists())

    def test_busy(self):
        c.idle.return_value = False
        with self.assertRaises(RuntimeError):
            c.shutdown(False)
        c.rpc.assert_not_called()

    def test_trial(self):
        c.shutdown(True)
        self.assertFalse(c.CONF.exists() or c.PENDING.exists())
        c.rpc.assert_called_with('cancel')
        self.assertFalse(any('start' in a.args for a in c.ctl.call_args_list))

    def test_rejected(self):
        c.ctl.side_effect = ['', '', subprocess.TimeoutExpired('start', 12), '', 'reset']
        with self.assertRaises(subprocess.TimeoutExpired):
            c.shutdown(False)
        self.assertFalse(c.CONF.exists())
        c.rpc.assert_called_with('cancel')

    def test_accepted_timeout(self):
        c.idle.side_effect = [True, True, False]
        c.ctl.side_effect = ['', '', subprocess.TimeoutExpired('start', 12)]
        with self.assertRaises(RuntimeError):
            c.shutdown(False)
        self.assertTrue(c.CONF.exists())
        self.assertNotIn(call('cancel'), c.rpc.call_args_list)

    def test_stale(self):
        c.CONF.write_text(c.BODY)
        c.shutdown(True)
        self.assertEqual(c.rpc.call_args_list.count(call('cancel')),2)

    def test_uart(self):
        with patch.object(g,'Monitor') as m, patch.object(g,'FAULT',Mock(exists=lambda:False)), \
                patch.object(g,'protect',return_value=False), patch.object(g,'LED'), \
                patch.object(Path,'write_text'), patch.object(g.subprocess,'run'), \
                patch.object(g.os,'open',side_effect=OSError()) as op, patch.object(g.time,'sleep'):
            with self.assertRaisesRegex(RuntimeError,'UART unavailable'):
                g.hold()
            self.assertEqual(op.call_count,4)
            m.return_value.inspect.return_value=False
            with self.assertRaisesRegex(RuntimeError,'lost RO'):
                g.hold()
            self.assertEqual(op.call_count,4)


    def test_steady_wrap_and_retry(self):
        sent = []
        def send(fd, seq, steady):
            sent.append((seq, steady))
            if len(sent) == 36:
                raise OSError('retry')

        with patch.object(g,'Monitor') as m, patch.object(g,'FAULT',Mock(exists=lambda:False)), \
                patch.object(g,'protect',return_value=False), patch.object(g,'LED'), \
                patch.object(Path,'write_text'), patch.object(g.subprocess,'run'), \
                patch.object(g.os,'open',return_value=42), patch.object(g.os,'close'), \
                patch.object(g,'configure'), patch.object(g.time,'sleep'), \
                patch.object(g,'heartbeat',side_effect=send):
            m.return_value.inspect.side_effect = [True]*42 + [False]
            with self.assertRaisesRegex(RuntimeError, 'lost RO'):
                g.hold()
        arm = [(76,False),(80,False),(81,False),(82,True)]
        self.assertEqual(sent[:4], arm)
        self.assertEqual(sent[32:36], [(111,True),(80,True),(81,True),(82,True)])
        self.assertEqual(sent[36:], arm)


if __name__ == '__main__':
    unittest.main()
