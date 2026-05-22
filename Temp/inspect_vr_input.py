import unreal
paths = [
    '/Game/XRFramework/Input/Actions/IA_Menu_Interact_Right_Pressed',
    '/Game/XRFramework/Input/Actions/IA_Menu_Interact_Right_Released',
    '/Game/XRFramework/Input/Actions/IA_Grab_Right_Pressed',
    '/Game/XRFramework/Input/Actions/IA_Grab_Right_Released',
    '/Game/XRFramework/Input/Actions/IA_Shoot_Right',
    '/Game/XRFramework/Input/IMC_Menu',
    '/Game/XRFramework/Input/IMC_Default',
    '/Game/XRFramework/Input/IMC_Weapon_Right',
]
for path in paths:
    asset = unreal.EditorAssetLibrary.load_asset(path)
    print(f'ASSET {path}: {asset.get_class().get_name() if asset else "None"}')
    if not asset:
        continue
    if isinstance(asset, unreal.InputAction):
        triggers = asset.get_editor_property('triggers')
        print('  triggers:', [t.get_class().get_name() for t in triggers])
        value_type = asset.get_editor_property('value_type')
        print('  value_type:', value_type)
    elif isinstance(asset, unreal.InputMappingContext):
        mappings = asset.get_editor_property('mappings')
        for m in mappings:
            action = m.get_editor_property('action')
            key = m.get_editor_property('key')
            if action:
                print(f'  mapping: {action.get_path_name()} -> {key}')
