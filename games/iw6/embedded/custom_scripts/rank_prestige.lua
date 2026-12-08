if not Engine.InFrontend() then
	return
end

local ranked_squad_members = Cac.MaxSquadMemberCount( "squadMembers" )
local private_squad_members = Cac.MaxSquadMemberCount( "privateMatchSquadMembers" )

local function get_saved_xp( controller )
	controller = controller or Engine.GetFirstActiveController()

	if not Engine.HasPlayerData( controller ) then
		return 0
	end

	return tonumber( Engine.GetPlayerDataEx( controller, CoD.StatsGroup.Ranked, "experience" ) ) or 0
end

local function get_saved_rank( controller )
	return Lobby.GetRankForXP( get_saved_xp( controller ) ) or 0
end

local function get_saved_prestige( controller )
	controller = controller or Engine.GetFirstActiveController()

	if not Engine.HasPlayerData( controller ) then
		return 0
	end

	return tonumber( Engine.GetPlayerDataReservedInt( controller, CoD.StatsGroup.Ranked, "prestigeLevel" ) ) or 0
end

local function rank_xp( rank )
	local max_rank = Rank.GetMaxRank( CoD.PlayMode.Core )
	local clamped = LUI.clamp( rank, 0, max_rank )

	if clamped == max_rank then
		return Rank.GetRankMaxXP( clamped, CoD.PlayMode.Core )
	end

	return Rank.GetRankMinXP( clamped, CoD.PlayMode.Core )
end

local function set_rank( controller, _, _, ref )
	controller = controller or Engine.GetFirstActiveController()

	if not Engine.HasPlayerData( controller ) then
		return
	end

	local rank = tonumber( ref ) or 0
	local xp = rank_xp( rank )

	Engine.SetPlayerDataEx( controller, CoD.StatsGroup.Ranked, "experience", xp )

	for index = 0, ranked_squad_members - 1 do
		Engine.SetPlayerDataEx( controller, CoD.StatsGroup.Ranked, "squadMembers", index, "squadMemXP", xp )
	end

	for index = 0, private_squad_members - 1 do
		Engine.SetPlayerDataEx( controller, CoD.StatsGroup.Private, "privateMatchSquadMembers", index, "squadMemXP", xp )
	end

	Engine.Exec( "uploadstats", controller )
end

local function set_prestige( controller, _, _, ref )
	controller = controller or Engine.GetFirstActiveController()

	if not Engine.HasPlayerData( controller ) then
		return
	end

	local prestige = tonumber( ref ) or 0

	Engine.SetPlayerDataReservedInt( controller, CoD.StatsGroup.Ranked, "prestigeLevel", prestige )
	Engine.SetPlayerDataEx( controller, CoD.StatsGroup.Ranked, "prestige", prestige )
	Engine.Exec( "uploadstats", controller )
end

local function make_range_elements( last )
	local elements = {}

	for value = 0, last do
		table.insert( elements, tostring( value ) )
	end

	return elements
end

local function prestige_label( ref )
	local level = tonumber( ref ) or 0

	if level == 0 then
		return "No Prestige"
	end

	return "Prestige " .. tostring( level )
end

local customize_module = package.loaded["LUI.mp_menus.CacCustomize"]

local rank_field = {
	csv = RankTable.File,
	UnlockType = "Rank",
	ImpactsPlayercard = true,
	SelectionPopup = "cac_customize_buttons_popup",
	SelectionButtonFactory = customize_module and customize_module.CustomizePopupGridGenericButton,
	IsUnlocked = function ()
		return true
	end,
	GetSavedRef = function ( controller )
		return tostring( get_saved_rank( controller ) )
	end,
	SaveRef = set_rank,
	GetName = function ( ref )
		return Engine.MarkLocalized( Rank.GetRankDisplay( ref ) .. " - " .. Rank.GetFullRank( ref ) )
	end,
	GetDescription = function ( ref )
		return Rank.GetFullRank( ref )
	end,
	PreviewFunction = function ( controller, menu, _, ref )
		local rank = tonumber( ref ) or 0

		menu:processEvent( {
			name = "update_playercard",
			rank = rank,
			experience = rank_xp( rank ),
			prestige = get_saved_prestige( controller )
		} )
	end
}

local prestige_field = {
	csv = RankIconTable.File,
	UnlockType = "Prestige",
	ImpactsPlayercard = true,
	SelectionPopup = "cac_customize_grid_popup",
	SelectionButtonFactory = customize_module and customize_module.CustomizePopupGridGraphicalButton,
	IsUnlocked = function ()
		return true
	end,
	GetSavedRef = function ( controller )
		return tostring( get_saved_prestige( controller ) )
	end,
	SaveRef = set_prestige,
	GetName = function ( ref )
		return Engine.MarkLocalized( prestige_label( ref ) )
	end,
	GetDescription = function ( ref )
		return prestige_label( ref )
	end,
	GetUIMaterial = function ( ref )
		return Rank.GetRankIcon( get_saved_rank( Engine.GetFirstActiveController() ), tonumber( ref ) or 0 )
	end,
	PreviewFunction = function ( controller, menu, _, ref )
		local rank = get_saved_rank( controller )

		menu:processEvent( {
			name = "update_playercard",
			rank = rank,
			experience = rank_xp( rank ),
			prestige = tonumber( ref ) or 0
		} )
	end
}

local original_get_prestige = Cac.GetPrestigeLevel

Cac.GetPrestigeLevel = function ( controller, squad_location )
	if Engine.IsAliensMode() then
		return original_get_prestige( controller, squad_location )
	end

	return get_saved_prestige( controller )
end

local original_get_char_data = GetCharDataForSquadMember

GetCharDataForSquadMember = function ( window, controller, member_index )
	local data = original_get_char_data( window, controller, member_index )

	if data and not Engine.IsAliensMode() then
		data.experience = get_saved_xp( controller )
		data.rank = Lobby.GetRankForXP( data.experience )
		data.prestige = get_saved_prestige( controller )
	end

	return data
end

local original_get_reqs = Cac.Customization.GetReqsStringForItem

Cac.Customization.GetReqsStringForItem = function ( ref, field, ... )
	if field == rank_field or field == prestige_field then
		return field.GetDescription( ref ), ""
	end

	return original_get_reqs( ref, field, ... )
end

local function make_customize_button( id, title, desc, field, elements_fn )
	return {
		type = "UIGenericButton",
		id = id,
		properties = {
			variant = GenericButtonSettings.Variants.Plain,
			button_text = title,
			desc_text = desc,
			button_action_func = function ( button, event )
				local scoped = LUI.FlowManager.GetMenuScopedDataByMenuName( "cac_customize_main" )
				scoped.currentField = field
				scoped.specialField = false
				scoped.currentPage = 1
				scoped.rowsOffset = 0
				scoped.currentButtonSlot = 1
				scoped.categories = {
					{
						name = title,
						elements = elements_fn()
					}
				}
				LUI.FlowManager.RequestPopupMenu( button, field.SelectionPopup, true, event.controller, false )
			end,
			button_over_func = function ( button )
				local scoped = LUI.FlowManager.GetMenuScopedDataByMenuName( "cac_customize_main" )
				scoped.currentField = field
				scoped.specialField = false
				button:dispatchEventToRoot( {
					name = "current_field_changed",
					immediate = true
				} )
				button:processEvent( {
					name = "content_refresh"
				} )
				button:dispatchEventToRoot( {
					name = "show_playercard",
					immediate = true,
					fade = 100
				} )
				button:dispatchEventToRoot( {
					name = "hide_warning",
					immediate = true
				} )
			end
		}
	}
end

local build_customize = LUI.MenuBuilder.m_definitions.cac_customize_main

LUI.MenuBuilder.m_definitions.cac_customize_main = function ( ... )
	local menu = build_customize( ... )

	if Engine.IsAliensMode() or not menu or not menu.children then
		return menu
	end

	for _, child in ipairs( menu.children ) do
		if child.type == "UISquadMemberWindow" and child.properties then
			child.properties.card_props = child.properties.card_props or {}
			child.properties.card_props.force_show_rank = true
		elseif child.id == "fields_vlist" and child.children then
			local insert_at = #child.children + 1

			for index, item in ipairs( child.children ) do
				if item.id == "button_CLAN_TAG" then
					insert_at = index + 1
					break
				elseif item.type == "button_desc_text" then
					insert_at = index
				end
			end

			local rank_button = make_customize_button(
				"button_RANK",
				Engine.Localize( "@LUA_MENU_RANK_CAPS" ),
				"Choose your multiplayer rank.",
				rank_field,
				function ()
					return make_range_elements( Rank.GetMaxRank( CoD.PlayMode.Core ) )
				end
			)

			local prestige_button = make_customize_button(
				"button_PRESTIGE",
				"PRESTIGE",
				"Choose your multiplayer prestige.",
				prestige_field,
				function ()
					return make_range_elements( Lobby.GetMaxPrestigeLevel() )
				end
			)

			table.insert( child.children, insert_at, rank_button )
			table.insert( child.children, insert_at + 1, prestige_button )
		end
	end

	return menu
end
