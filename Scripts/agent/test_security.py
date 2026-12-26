"""python Scripts/agent/test_security.py : the development tools stay local and out of the shipped game."""
import json
import pathlib
import re
import unittest
import urllib.parse

ROOT = pathlib.Path(__file__).resolve().parents[2]
# Plugins that let an outside program drive the engine.
REMOTE_CONTROL = {'ModelContextProtocol', 'AllToolsets'}


def text(name):
    return (ROOT / name).read_text(encoding='utf-8-sig')


class DevelopmentToolsStayLocal(unittest.TestCase):
    def test_remote_control_plugins_never_ship(self):
        plugins = json.loads(text('UnrealMCPTest.uproject'))['Plugins']
        open_ = sorted(p['Name'] for p in plugins if p['Name'] in REMOTE_CONTROL and p.get('Enabled')
                       and p.get('TargetAllowList') != ['Editor'])
        self.assertEqual(open_, [])

    def test_remote_python_does_not_leave_the_machine(self):
        ini = text('Config/DefaultEngine.ini')
        self.assertIn('RemoteExecutionMulticastBindAddress=127.0.0.1', ini)
        self.assertIn('RemoteExecutionMulticastTtl=0', ini)

    def test_agents_reach_the_editor_on_the_loopback_only(self):
        for server in json.loads(text('.mcp.json'))['mcpServers'].values():
            self.assertIn(urllib.parse.urlparse(server['url']).hostname, ('127.0.0.1', 'localhost', '::1'))

    def test_no_access_token_is_versioned_in_the_settings(self):
        for ini in (ROOT / 'Config').glob('*.ini'):
            found = re.findall(r'^\s*\w*(?:Token|Password|Secret|ApiKey)\w*=\S+', ini.read_text(encoding='utf-8-sig',
                                                                                        errors='replace'), re.M | re.I)
            self.assertEqual(len(found), 0, ini.name)


if __name__ == '__main__':
    unittest.main()
