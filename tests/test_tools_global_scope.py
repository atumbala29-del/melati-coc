"""Portable checks for global Tools policy. Windows Qt tests are still required."""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
read = lambda x: (root / x).read_text(encoding='utf-8')
profile = read('src/core/ProfileManager.cpp')
header = read('src/core/ProfileManager.h')
automation = read('src/pages/AutomationPage.cpp')
automation_h = read('src/pages/AutomationPage.h')
tools = read('src/pages/ToolsPage.cpp')
config = read('src/core/AutomationConfig.cpp')
runtime = read('src/core/RuntimeEngine.cpp')
translation = read('src/UiLanguage.cpp')

def fn(name, following):
    start = profile.index(name)
    end = profile.index(following, start + len(name))
    return profile[start:end]

assert 'QJsonObject loadToolsAutomation() const;' in header
assert 'bool saveToolsAutomation(const QJsonObject &automation);' in header
assert 'root["global_tools_automation"] = AutomationConfig::normalized(automation);' in profile
assert 'return root.value("global_tools_automation").isObject()' in profile
assert 'initialGlobalAutomation' in profile
assert 'root.value("active_profile").toString("Default")' in profile
assert 'profile.value("config").toObject().value("automation").toObject()' in profile
assert 'profiles.json.before-global-tools.bak' in read('README_TOOLS_GLOBAL_20261123.txt')
assert 'm_storagePath + ".before-global-tools.bak"' in profile
assert '!oldDocument.object().value("global_tools_automation").isObject()' in profile
assert 'QLockFile lock(m_storagePath + ".lock")' in fn('bool ProfileManager::saveToolsAutomation','DashboardData ProfileManager::loadDashboard')
assert 'QSaveFile file(m_storagePath)' in fn('bool ProfileManager::writeRoot','bool ProfileManager::setActiveProfile')
load = fn('ConfigData ProfileManager::loadConfig','QJsonObject ProfileManager::loadToolsAutomation')
assert 'config.automation = root.value("global_tools_automation")' in load
assert 'return m_sessionConfig' in load  # running sessions retain snapshots
# Saving a profile must not replace the shared Tools policy.
for save, next_save in [('saveConfig','saveDashboard'),('saveDashboard','saveLineup'),('saveLineup','saveProfile')]:
    section = fn(f'bool ProfileManager::{save}', f'bool ProfileManager::{next_save}')
    assert 'global_tools_automation' not in section
assert 'global_tools_automation' not in fn('bool ProfileManager::saveProfile','void ProfileManager::setSessionOverride')
assert 'm_draft=m_profiles->loadToolsAutomation()' in automation
assert 'm_profiles->saveToolsAutomation(normalized)' in automation
assert 'm_profiles->saveToolsAutomation(automation)' in automation
assert 'm_profiles->loadToolsAutomation().value(key)' in automation
assert 'saveConfig(config)' not in automation
assert 'Per profil · Tekan Simpan untuk menerapkan.' not in automation
assert 'm_profile;' not in automation_h
assert 'GLOBAL · Berlaku untuk semua profil.' in automation and translation
assert 'GLOBAL · Semua Profil' in tools
assert '->globalPath(' in tools
for k in ('legacy_wave_select_ms','legacy_wave_drop_ms','legacy_wave_group_ms','legacy_wave_group_size',
          'wall_check_attacks', 'zoom_method','event_steps','check_worker_before_upgrade'):
    assert k in config or k in automation, k
assert 'snapshot.config = m_profileManager->loadConfig()' in runtime
print('PASS: shared Automation, one-time migration, backup, isolated profile saves, session snapshot, global Tools UI')
