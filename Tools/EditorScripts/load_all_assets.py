import unreal
reg = unreal.AssetRegistryHelpers.get_asset_registry()
assets = reg.get_assets_by_path("/Game", recursive=True)
n = 0
for a in assets:
    p = str(a.package_name)
    if p.startswith("/Game/__External"):
        continue
    unreal.EditorAssetLibrary.load_asset(p); n += 1
unreal.log("G356 LOADED %d packages" % n)
