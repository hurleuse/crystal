local console_engine = setmetatable( {
	IsConsoleGame = function ()
		return true
	end
}, {
	__index = Engine
} )

if Engine.InFrontend() then
	local customize = package.loaded["LUI.mp_menus.CacCustomize"]
	local build_customize = LUI.MenuBuilder.m_definitions.cac_customize_main

	LUI.MenuBuilder.m_definitions.cac_customize_main = function ( ... )
		rawset( customize, "Engine", console_engine )
		local menu = build_customize( ... )
		rawset( customize, "Engine", nil )

		return menu
	end

	return
end

local tag_splitting_huds = {
	"LUI.mp_hud.KillCamHud",
	"LUI.mp_hud.ScorelistHud",
	"LUI.mp_hud.SpectatorHud",
	"LUI.mp_hud.SplashesHud"
}

for _, name in ipairs( tag_splitting_huds ) do
	local hud = package.loaded[name]

	if hud then
		rawset( hud, "Engine", console_engine )
	end
end
