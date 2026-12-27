# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Check packaged UI and protocol boundaries after removal of upstream features."""
from pathlib import Path
import plistlib
import re
import xml.etree.ElementTree as ET
ROOT = Path(__file__).resolve().parents[2]
NEWVIEW = ROOT / 'indra/newview'
# Retired classifieds copy, notifications and settings are physically absent.
string_files = list((NEWVIEW / 'skins/default/xui').rglob('strings.xml'))
notification_files = list((NEWVIEW / 'skins/default/xui').rglob('notifications.xml'))
retired_strings = ('TooltipClassifiedUrl', 'ClassifiedClicksTxt', 'ClassifiedUpdateAfterPublish',
                   'NoPicksClassifiedsText', 'NoClassifiedsText', 'NoAvatarPicksClassifiedsText',
                   'NoAvatarClassifiedsText', 'PicksClassifiedsLoadingText', 'to publish a classified ad')
for path in string_files:
    strings = path.read_text()
    for retired in retired_strings:
        assert retired not in strings, f'{path}: {retired}'
    if path.parent.name != 'en':
        assert 'PicksLoadingText' in strings, path
retired_notifications = ('DeleteClassified', 'ClassifiedSave', 'ClassifiedInsufficientFunds',
                         'ProfileDeleteClassified', 'ProfileUnpublishedClassified', 'BlankClassifiedName',
                         'MinClassifiedPrice', 'ClassifiedMustBeAlphanumeric', 'TeleportToClassified',
                         'PublishClassified', 'SetClassifiedMature', 'NoClassifieds', 'RegionDisallowsClassifieds')
for path in notification_files:
    notifications = path.read_text()
    for retired in retired_notifications:
        assert f'name="{retired}"' not in notifications, f'{path}: {retired}'
settings = (NEWVIEW / 'app_settings/settings.xml').read_text()
assert '<key>EnableClassifieds</key>' not in settings
# Legacy directory and classifieds sources/layouts are physically absent.
for retired in ('llfloaterdirectory', 'llfloaterclassified', 'llclassifiedinfo',
                'llpanelclassified', 'llpaneldirbrowser', 'llpaneldirclassified',
                'llpaneldirevents', 'llpaneldirgroups', 'llpaneldirland',
                'llpaneldirpeople', 'llpaneldirplaces', 'llpaneldirweb'):
    for suffix in ('.cpp', '.h'):
        assert not (NEWVIEW / (retired + suffix)).exists(), retired
for pattern in ('floater_directory.xml', 'floater_classified.xml',
                'panel_dir_*.xml', 'panel_classified_info.xml',
                'panel_profile_classified*.xml', 'panel_fs_search_legacy_classifieds.xml'):
    assert not list((NEWVIEW / 'skins/default/xui').rglob(pattern)), pattern
# Legacy classifieds are removed from the native profile tabs.
profile = ET.parse(NEWVIEW / 'skins/default/xui/en/floater_profile.xml').getroot()
assert not any(node.get('name') == 'panel_profile_classifieds' for node in profile.iter())
assert not list((NEWVIEW / 'skins/default/xui').rglob('panel_profile_classifieds.xml'))

# No active Classifieds client code, message handlers, payment copy or search tabs remain.
for rel in ('fsfloatersearch.cpp', 'fsfloatersearch.h',
            'llavatarpropertiesprocessor.cpp', 'llavatarpropertiesprocessor.h',
            'llstartup.cpp', 'llviewermessage.cpp'):
    source = (NEWVIEW / rel).read_text()
    assert 'classified' not in source.lower(), f'residual Classifieds code in {rel}'
for rel in ('llclassifiedflags.cpp', 'llclassifiedflags.h'):
    assert not (ROOT / 'indra/llmessage' / rel).exists(), rel
for path in (NEWVIEW / 'skins/default/xui').rglob('floater_fs_search.xml'):
    root = ET.parse(path).getroot()
    assert not any(node.get('name') == 'panel_ls_classifieds' for node in root.iter()), path
contract = (ROOT / 'tests/forme/ui_functions_contract.json').read_text()
assert 'classified' not in contract.lower(), 'removed Classifieds resources remain in the UI contract'

# Legacy virtual-currency purchase windows and entry points are physically absent.
for retired in ('llbuycurrencyhtml', 'llcurrencyuimanager',
                'llfloaterbuycurrency', 'llfloaterbuycurrencyhtml'):
    for suffix in ('.cpp', '.h'):
        assert not (NEWVIEW / (retired + suffix)).exists(), retired
    assert retired + '.cpp' not in (NEWVIEW / 'CMakeLists.txt').read_text(), retired
for pattern in ('floater_buy_currency.xml', 'floater_buy_currency_html.xml'):
    assert not list((NEWVIEW / 'skins/default/xui').rglob(pattern)), pattern
assert 'QuickBuyCurrency' not in settings
for path in (NEWVIEW / 'skins').rglob('panel_status_bar.xml'):
    panel = path.read_text()
    assert 'buyL' not in panel and 'buycurrencylabel' not in panel, path
    assert 'balance_label' in panel, path
assert 'Buy and Sell L' + chr(36) not in (NEWVIEW / 'skins/default/xui/en/menu_viewer.xml').read_text()
for path in notification_files:
    notifications = path.read_text()
    for retired in ('CouldNotBuyCurrency', 'CouldNotBuyCurrencyOS',
                    'PromptGoToCurrencyPage', 'BuyLindenDollarSuccess'):
        assert f'name="{retired}"' not in notifications, f'{path}: {retired}'
payment_notifications = (NEWVIEW / 'skins/default/xui/en/notifications.xml').read_text()
for retained in ('PaymentSent', 'PaymentReceived', 'PaymentFailure', 'NotEnoughCurrency'):
    assert f'name="{retained}"' in payment_notifications, retained

# Preserve the legacy Marketplace browser as well as Marketplace Listings.
for path in ('llfloatermarketplace.cpp', 'llfloatermarketplace.h'):
    assert (NEWVIEW / path).exists(), path
assert 'llfloatermarketplace.cpp' in (NEWVIEW / 'CMakeLists.txt').read_text()
for locale in ('de', 'en', 'fr', 'ja', 'pl', 'pt', 'zh'):
    assert (NEWVIEW / f'skins/default/xui/{locale}/floater_marketplace.xml').exists(), locale

# Retired payment/land-holdings windows are physically absent; core parcel editing remains.
for retired in ('llfloaterlandholdings', 'llfloateraddpaymentmethod'):
    for suffix in ('.cpp', '.h'):
        assert not (NEWVIEW / (retired + suffix)).exists(), retired
    assert retired + '.cpp' not in (NEWVIEW / 'CMakeLists.txt').read_text(), retired
assert 'AddPaymentMethod' not in (NEWVIEW / 'skins/default/xui/en/notifications.xml').read_text()
assert not list((NEWVIEW / 'skins/default/xui').rglob('floater_land_holdings.xml'))
assert not list((NEWVIEW / 'skins/default/xui').rglob('floater_add_payment_method.xml'))

removed_modules = ('llviewerhelp', 'llviewerhelputil', 'llfloaterhelpbrowser', 'llfloaterhowto', 'llfloaterhud',
                   'llurlfloaterdispatchhandler')
for name in removed_modules:
    for suffix in ('.cpp', '.h'):
        assert not (NEWVIEW / (name + suffix)).exists(), name
    assert name + '.cpp' not in (NEWVIEW / 'CMakeLists.txt').read_text(), name
removed_reference = re.compile(rb'\b(?:' + b'|'.join(name.encode('ascii') for name in removed_modules) + rb')\b', re.IGNORECASE)
for path in (ROOT / 'indra').rglob('*'):
    if path.is_file() and (path.suffix in ('.cpp', '.h', '.cmake') or path.name == 'CMakeLists.txt'):
        assert not removed_reference.search(path.read_bytes()), f'Reference to removed feature: {path}'

viewer_window = (NEWVIEW / 'llviewerwindow.cpp').read_text()
world_ui = viewer_window.split('void LLViewerWindow::initWorldUI()', 1)[1].split('void LLViewerWindow::shutdownViews()', 1)[0]
world_ui = re.sub(r'/\*[\s\S]*?\*/|//[^\n]*', '', world_ui)
for floater in ('destinations', 'avatar_welcome_pack', 'search', 'legacy_search', 'marketplace'):
    assert not re.search(rf'LLFloaterReg::getInstance\(\s*"{floater}"', world_ui), (
        'World UI must not preload legacy browser floaters', floater)

removed = {'panel_preferences_colors.xml', 'panel_preferences_custom_colors.xml', 'floater_help_browser.xml', 'floater_how_to.xml', 'floater_hud.xml'}
for path in (NEWVIEW / 'skins').rglob('*.xml'):
    assert path.name not in removed, path
    tree = ET.parse(path)
    for node in tree.iter():
        if node.tag in ('menu', 'context_menu'):
            assert node.get('name') not in ('Help', 'Content'), path
        assert node.get('filename') not in removed, path
        assert node.get('function') not in ('ShowHelp', 'ToggleHelp', 'Help.ToggleHowTo'), path
        assert node.get('help_button') != 'true', path
plist = plistlib.loads((NEWVIEW / 'Info-Firestorm.plist').read_bytes())
assert [scheme for kind in plist['CFBundleURLTypes'] for scheme in kind['CFBundleURLSchemes']] == ['fmw']
manifest = (NEWVIEW / 'viewer_manifest.py').read_text()
for old in ('register_hopprotocol.sh', 'register_secondlifeprotocol.sh', 'handle_secondlifeprotocol.sh'):
    assert old not in manifest, old
assert 'register_fmwprotocol.sh' in manifest
assert 'ForMeAvatarBadges::updateSelf()' in (NEWVIEW / 'llappviewer.cpp').read_text()
assert 'ForMeAvatarBadge' in (NEWVIEW / 'llviewerregion.cpp').read_text()
assert 'id == gAgent.getID()' in (NEWVIEW / 'fsavatarbadges.h').read_text()
assert 'getCapability("ForMeAvatarBadge").empty()' in (NEWVIEW / 'fsavatarbadges.h').read_text()
assert 'secondlife:/app/' not in (NEWVIEW / 'llappviewermacosx.cpp').read_text()
print('PASS removed feature sources/resources, fmw packaging and own badge capability wiring')
 not in (NEWVIEW / 'skins/default/xui/en/menu_viewer.xml').read_text()
for path in notification_files:
    notifications = path.read_text()
    for retired in ('CouldNotBuyCurrency', 'CouldNotBuyCurrencyOS',
                    'PromptGoToCurrencyPage', 'BuyLindenDollarSuccess'):
        assert f'name="{retired}"' not in notifications, f'{path}: {retired}'
payment_notifications = (NEWVIEW / 'skins/default/xui/en/notifications.xml').read_text()
for retained in ('PaymentSent', 'PaymentReceived', 'PaymentFailure', 'NotEnoughCurrency'):
    assert f'name="{retained}"' in payment_notifications, retained

# Preserve the legacy Marketplace browser as well as Marketplace Listings.
for path in ('llfloatermarketplace.cpp', 'llfloatermarketplace.h'):
    assert (NEWVIEW / path).exists(), path
assert 'llfloatermarketplace.cpp' in (NEWVIEW / 'CMakeLists.txt').read_text()
for locale in ('de', 'en', 'fr', 'ja', 'pl', 'pt', 'zh'):
    assert (NEWVIEW / f'skins/default/xui/{locale}/floater_marketplace.xml').exists(), locale



# Retired payment/land-holdings windows are physically absent; core parcel editing remains.
for retired in ('llfloaterlandholdings', 'llfloateraddpaymentmethod'):
    for suffix in ('.cpp', '.h'):
        assert not (NEWVIEW / (retired + suffix)).exists(), retired
    assert retired + '.cpp' not in (NEWVIEW / 'CMakeLists.txt').read_text(), retired
assert 'AddPaymentMethod' not in (NEWVIEW / 'skins/default/xui/en/notifications.xml').read_text()
assert not list((NEWVIEW / 'skins/default/xui').rglob('floater_land_holdings.xml'))
assert not list((NEWVIEW / 'skins/default/xui').rglob('floater_add_payment_method.xml'))

removed_modules = ('llviewerhelp', 'llviewerhelputil', 'llfloaterhelpbrowser', 'llfloaterhowto', 'llfloaterhud',
                   'llurlfloaterdispatchhandler')
for name in removed_modules:
    for suffix in ('.cpp', '.h'):
        assert not (NEWVIEW / (name + suffix)).exists(), name
    assert name + '.cpp' not in (NEWVIEW / 'CMakeLists.txt').read_text(), name
removed_reference = re.compile(rb'\b(?:' + b'|'.join(name.encode('ascii') for name in removed_modules) + rb')\b', re.IGNORECASE)
for path in (ROOT / 'indra').rglob('*'):
    if path.is_file() and (path.suffix in ('.cpp', '.h', '.cmake') or path.name == 'CMakeLists.txt'):
        assert not removed_reference.search(path.read_bytes()), f'Reference to removed feature: {path}'

viewer_window = (NEWVIEW / 'llviewerwindow.cpp').read_text()
world_ui = viewer_window.split('void LLViewerWindow::initWorldUI()', 1)[1].split('void LLViewerWindow::shutdownViews()', 1)[0]
world_ui = re.sub(r'/\*[\s\S]*?\*/|//[^\n]*', '', world_ui)
for floater in ('destinations', 'avatar_welcome_pack', 'search', 'legacy_search', 'marketplace'):
    assert not re.search(rf'LLFloaterReg::getInstance\(\s*"{floater}"', world_ui), (
        'World UI must not preload legacy browser floaters', floater)

removed = {'panel_preferences_colors.xml', 'panel_preferences_custom_colors.xml', 'floater_help_browser.xml', 'floater_how_to.xml', 'floater_hud.xml'}
for path in (NEWVIEW / 'skins').rglob('*.xml'):
    assert path.name not in removed, path
    tree = ET.parse(path)
    for node in tree.iter():
        if node.tag in ('menu', 'context_menu'):
            assert node.get('name') not in ('Help', 'Content'), path
        assert node.get('filename') not in removed, path
        assert node.get('function') not in ('ShowHelp', 'ToggleHelp', 'Help.ToggleHowTo'), path
        assert node.get('help_button') != 'true', path
plist = plistlib.loads((NEWVIEW / 'Info-Firestorm.plist').read_bytes())
assert [scheme for kind in plist['CFBundleURLTypes'] for scheme in kind['CFBundleURLSchemes']] == ['fmw']
manifest = (NEWVIEW / 'viewer_manifest.py').read_text()
for old in ('register_hopprotocol.sh', 'register_secondlifeprotocol.sh', 'handle_secondlifeprotocol.sh'):
    assert old not in manifest, old
assert 'register_fmwprotocol.sh' in manifest
assert 'ForMeAvatarBadges::updateSelf()' in (NEWVIEW / 'llappviewer.cpp').read_text()
assert 'ForMeAvatarBadge' in (NEWVIEW / 'llviewerregion.cpp').read_text()
assert 'id == gAgent.getID()' in (NEWVIEW / 'fsavatarbadges.h').read_text()
assert 'getCapability("ForMeAvatarBadge").empty()' in (NEWVIEW / 'fsavatarbadges.h').read_text()
assert 'secondlife:/app/' not in (NEWVIEW / 'llappviewermacosx.cpp').read_text()
print('PASS removed feature sources/resources, fmw packaging and own badge capability wiring')
