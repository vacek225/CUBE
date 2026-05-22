import unreal
for path in [
    '/Game/XRFramework/Input/IMC_Menu',
    '/Game/XRFramework/Input/IMC_Default',
    '/Game/XRFramework/Input/IMC_Weapon_Right',
]:
    asset = unreal.EditorAssetLibrary.load_asset(path)
    print(f'ASSET {path}')
    try:
        mappings = asset.get_mappings()
    except Exception as e:
        print('  get_mappings failed:', e)
        continue
    for m in mappings:
        action = m.get_editor_property('action')
        key = m.get_editor_property('key')
        print(f'  mapping: {action.get_path_name() if action else None} -> {key}')
