if Engine.InFrontend() then
	return
end

local stock_safe_zone_size = GameX.GetSafeZoneSize

GameX.GetSafeZoneSize = function ( horizontal, vertical )
	return stock_safe_zone_size(
		horizontal or Engine.GetDvarFloat( "safeArea_horizontal" ),
		vertical or Engine.GetDvarFloat( "safeArea_vertical" )
	)
end

local build_hud = LUI.MenuBuilder.m_types.hud

if not build_hud then
	return
end

local edges = { "left", "top", "right", "bottom" }

local screen_layers = {
	"cornersHudId",
	"overlayHudId",
	"gameMessageHudId",
	"hintsHudId",
	"killCamHudId",
	"lowHealthHudId",
	"pointsPopupHudId",
	"screenEffectsHudDef",
	"matchStartHudId",
	"damageFeedbackHudId",
	"hudIconTypeHudId",
	"fireTeamHudId"
}

local cover_screen = function ( hud )
	local screen = { hud:getRootParent():getCurrentGlobalRect() }
	local inset = { hud:getCurrentGlobalRect() }

	if not inset[1] then
		return
	end

	local offsets = {}
	local state = {}

	for index, edge in ipairs( edges ) do
		offsets[index] = screen[index] - inset[index]
		state[edge] = offsets[index]
		state[edge .. "Anchor"] = true
	end

	local covered = table.concat( offsets, "," )

	if hud.covered == covered then
		return
	end

	hud.covered = covered

	for _, id in ipairs( screen_layers ) do
		local layer = hud:getFirstDescendentById( id )

		if layer then
			layer:registerAnimationState( "cover_screen", state )
			layer:animateToState( "cover_screen", 0 )
		end
	end
end

LUI.MenuBuilder.m_types.hud = function ( ... )
	local hud = build_hud( ... )
	hud:registerEventHandler( "cover_screen", cover_screen )
	hud:addElement( LUI.UITimer.new( 200, "cover_screen" ) )

	return hud
end
