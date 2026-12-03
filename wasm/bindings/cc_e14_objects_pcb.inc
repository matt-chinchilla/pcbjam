// Copyright (C) 2026 Circuit Center Inc
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Train 19, the board's objects (lane e14): textually included by pcbnew_embind.cpp after the
// lane faces, outside any KICAD_MERGED_EMBIND guard (include subdir pcbnew). It sees the TU's
// includes and helpers (pcbFrame()) and calls them without editing them.
//
// What KiCad's Appearance panel holds on its Objects and Nets tabs, for a host's own panel (the
// island never shows KiCad's): each visibility item's box and, for the six classes KiCad gives
// one, its opacity; and the net highlight, by net name. Three exports:
//
//   kicadBoardObjectsGet()            -> {"items": {<name>: {"visible"?: bool, "opacity"?: number}},
//                                         "nets": [{"code": int, "name": string}],
//                                         "lit": [string]}      ("" with no board frame)
//   kicadBoardObjectsSet( patch )      -> bool   patch {<name>: {"visible"?: bool, "opacity"?: number}}
//   kicadBoardNetsHighlight( names )   -> bool   names [string], [] clears the highlight
//
// <name> is KiCad's own name for the item (VisibilityLayerToString: tracks, vias, pads, zones,
// shapes, bitmaps, footprints_front, footprints_back, footprint_values, footprint_references,
// footprint_text, footprint_anchors, ly_points, ratsnest, drc_warnings, drc_errors,
// drc_exclusions, locked_item_shadows, conflict_shadows, board_outline_area, drawing_sheet,
// grid), as the project's .kicad_prl names it. "visible" is offered for every item but shapes
// (KiCad's panel gives Filled Shapes a slider and no box); "opacity" (0 to 1) for tracks, vias,
// pads, zones, shapes and bitmaps.
//
// A set takes the WHOLE change of one press in one call: it is checked synchronously (a board
// frame, every name known, every value of its kind, at least one key per item), then applied in
// ONE coroutine run with one refresh at its end. Never APPEARANCE_CONTROLS::OnBoardChanged()
// (it rebuilds the hidden pane's every widget: about 120 ms a call, measured on the layer
// bridge 2026-12-03): KiCad's pane is chrome-hidden, its widgets only show the board's and the
// frame's state, and it reads them fresh whenever KiCad rebuilds it, so nothing of it is kept
// in step here. The opacities go through the frame's SetDisplayOptions, once per call and only
// when one changed, as KiCad's own slider does per event.

#include <algorithm>
#include <map>
#include <optional>
#include <set>
#include <vector>
#include <pcb_display_options.h>
#include <render_settings.h>
#include <gal/painter.h>
#include <settings/layer_settings_utils.h>

namespace cc_e14
{
namespace objects
{
/** The six opacities KiCad's panel offers; NONE for an item that has none. */
enum class OPACITY { NONE, TRACK, VIA, PAD, ZONE, SHAPE, IMAGE };

OPACITY opacityOf( VISIBILITY_LAYER aItem )
{
    switch( aItem )
    {
    case VISIBILITY_LAYER::TRACKS:  return OPACITY::TRACK;
    case VISIBILITY_LAYER::VIAS:    return OPACITY::VIA;
    case VISIBILITY_LAYER::PADS:    return OPACITY::PAD;
    case VISIBILITY_LAYER::ZONES:   return OPACITY::ZONE;
    case VISIBILITY_LAYER::SHAPES:  return OPACITY::SHAPE;
    case VISIBILITY_LAYER::BITMAPS: return OPACITY::IMAGE;
    default:                        return OPACITY::NONE;
    }
}

/** KiCad's panel gives every item a box but Filled Shapes. */
bool hasBox( VISIBILITY_LAYER aItem )
{
    return aItem != VISIBILITY_LAYER::SHAPES;
}

double& opacityField( PCB_DISPLAY_OPTIONS& aOpts, OPACITY aWhich )
{
    switch( aWhich )
    {
    case OPACITY::TRACK: return aOpts.m_TrackOpacity;
    case OPACITY::VIA:   return aOpts.m_ViaOpacity;
    case OPACITY::PAD:   return aOpts.m_PadOpacity;
    case OPACITY::ZONE:  return aOpts.m_ZoneOpacity;
    case OPACITY::SHAPE: return aOpts.m_FilledShapeOpacity;
    default:             return aOpts.m_ImageOpacity;
    }
}

constexpr int FIRST_ITEM = static_cast<int>( VISIBILITY_LAYER::TRACKS );
constexpr int LAST_ITEM = static_cast<int>( VISIBILITY_LAYER::GRID );

/** The item a name gives, or nothing for a name KiCad does not have. */
std::optional<VISIBILITY_LAYER> itemNamed( const std::string& aName )
{
    for( int i = FIRST_ITEM; i <= LAST_ITEM; ++i )
    {
        VISIBILITY_LAYER item = static_cast<VISIBILITY_LAYER>( i );

        if( VisibilityLayerToString( item ) == aName )
            return item;
    }

    return std::nullopt;
}

/** An item's box as the frame shows it: the ratsnest's and the grid's are the frame's own settings. */
bool shown( PCB_EDIT_FRAME* aFrame, VISIBILITY_LAYER aItem )
{
    if( aItem == VISIBILITY_LAYER::RATSNEST )
        return aFrame->GetPcbNewSettings()->m_Display.m_ShowGlobalRatsnest;

    if( aItem == VISIBILITY_LAYER::GRID )
        return aFrame->IsGridVisible();

    return aFrame->GetBoard()->IsElementVisible( RenderLayerFromVisibilityLayer( aItem ) );
}

KIGFX::RENDER_SETTINGS* renderSettings( PCB_EDIT_FRAME* aFrame )
{
    return aFrame->GetCanvas()->GetView()->GetPainter()->GetSettings();
}

json stateJson( PCB_EDIT_FRAME* aFrame )
{
    BOARD*                     board = aFrame->GetBoard();
    const PCB_DISPLAY_OPTIONS& opts = aFrame->GetDisplayOptions();
    PCB_DISPLAY_OPTIONS        readable = opts;
    json                       items = json::object();

    for( int i = FIRST_ITEM; i <= LAST_ITEM; ++i )
    {
        VISIBILITY_LAYER item = static_cast<VISIBILITY_LAYER>( i );
        json             row = json::object();

        if( hasBox( item ) )
            row["visible"] = shown( aFrame, item );

        if( OPACITY which = opacityOf( item ); which != OPACITY::NONE )
            row["opacity"] = opacityField( readable, which );

        items[VisibilityLayerToString( item )] = row;
    }

    json nets = json::array();

    for( NETINFO_ITEM* net : board->GetNetInfo() )
    {
        if( net && net->GetNetCode() > 0 )
            nets.push_back( json{ { "code", net->GetNetCode() }, { "name", pcbjam_collab::toUtf8( net->GetNetname() ) } } );
    }

    json                    lit = json::array();
    KIGFX::RENDER_SETTINGS* settings = renderSettings( aFrame );

    if( settings && settings->IsHighlightEnabled() )
    {
        for( int code : settings->GetHighlightNetCodes() )
        {
            if( NETINFO_ITEM* net = board->FindNet( code ); net && code > 0 )
                lit.push_back( pcbjam_collab::toUtf8( net->GetNetname() ) );
        }
    }

    return json{ { "items", items }, { "nets", nets }, { "lit", lit } };
}

/** One item's change, as checked. */
struct CHANGE
{
    VISIBILITY_LAYER      item;
    std::optional<bool>   visible;
    std::optional<double> opacity;
};

/** The patch read closed: every name KiCad's, every value an object of the keys that item takes. */
std::optional<std::vector<CHANGE>> readPatch( const std::string& aPatch )
{
    json patch = json::parse( aPatch, nullptr, false );

    if( patch.is_discarded() || !patch.is_object() || patch.empty() )
        return std::nullopt;

    std::vector<CHANGE> changes;

    for( auto& [name, value] : patch.items() )
    {
        std::optional<VISIBILITY_LAYER> item = itemNamed( name );

        if( !item || !value.is_object() || value.empty() )
            return std::nullopt;

        CHANGE change{ *item, std::nullopt, std::nullopt };

        for( auto& [key, v] : value.items() )
        {
            if( key == "visible" && hasBox( *item ) && v.is_boolean() )
                change.visible = v.get<bool>();
            else if( key == "opacity" && opacityOf( *item ) != OPACITY::NONE && v.is_number()
                     && std::isfinite( v.get<double>() ) && v.get<double>() >= 0.0
                     && v.get<double>() <= 1.0 )
                change.opacity = v.get<double>();
            else
                return std::nullopt;
        }

        changes.push_back( change );
    }

    return changes;
}

/**
 * The patch applied, as KiCad's panel applies each of its controls (onObjectVisibilityChanged,
 * onObjectOpacitySlider), all of them before one refresh.
 */
void apply( PCB_EDIT_FRAME* aFrame, const std::vector<CHANGE>& aChanges )
{
    PCB_DISPLAY_OPTIONS opts = aFrame->GetDisplayOptions();
    bool                opacityChanged = false;
    bool                ratsnestChanged = false;
    std::map<VISIBILITY_LAYER, bool> boxes;

    for( const CHANGE& change : aChanges )
    {
        if( change.opacity )
        {
            double& field = opacityField( opts, opacityOf( change.item ) );

            if( field != *change.opacity )
            {
                field = *change.opacity;
                opacityChanged = true;
            }
        }

        if( change.visible )
            boxes[change.item] = *change.visible;
    }

    // Footprint Text is KiCad's meta box: it drags References and Values along, and either of
    // them shown shows it again (onObjectVisibilityChanged). An item the patch names itself
    // keeps the patch's value.
    if( auto text = boxes.find( VISIBILITY_LAYER::FOOTPRINT_TEXT ); text != boxes.end() )
    {
        boxes.try_emplace( VISIBILITY_LAYER::FOOTPRINT_REFERENCES, text->second );
        boxes.try_emplace( VISIBILITY_LAYER::FOOTPRINT_VALUES, text->second );
    }
    else
    {
        auto on = [&]( VISIBILITY_LAYER aItem )
        {
            auto it = boxes.find( aItem );
            return it != boxes.end() && it->second;
        };

        if( on( VISIBILITY_LAYER::FOOTPRINT_REFERENCES ) || on( VISIBILITY_LAYER::FOOTPRINT_VALUES ) )
            boxes[VISIBILITY_LAYER::FOOTPRINT_TEXT] = true;
    }

    KIGFX::VIEW* view = aFrame->GetCanvas()->GetView();

    for( const auto& [item, visible] : boxes )
    {
        if( shown( aFrame, item ) == visible )
            continue;

        if( item == VISIBILITY_LAYER::RATSNEST )
        {
            // KiCad's own path (PCB_CONTROL::ToggleRatsnest): the layer stays on for the local
            // ratsnest, the global one is the frame's setting.
            view->MarkTargetDirty( KIGFX::TARGET_NONCACHED );
            aFrame->GetPcbNewSettings()->m_Display.m_ShowGlobalRatsnest = visible;
            aFrame->SetElementVisibility( LAYER_RATSNEST, visible );
            ratsnestChanged = true;
        }
        else if( item == VISIBILITY_LAYER::GRID )
        {
            // The frame's grid setting; it marks the board's item and the view's layer too.
            aFrame->SetGridVisibility( visible );
        }
        else
        {
            aFrame->SetElementVisibility( RenderLayerFromVisibilityLayer( item ), visible );
        }
    }

    if( opacityChanged )
        aFrame->SetDisplayOptions( opts, false );

    if( ratsnestChanged )
    {
        aFrame->OnDisplayOptionsChanged();
        aFrame->GetCanvas()->RedrawRatsnest();
    }

    // KiCad's own Appearance pane shows these boxes and sliders too: rebuilt now while it is
    // on screen, else once when it is next shown (pcbnew_embind.cpp syncAppearancePane).
    syncAppearancePane( aFrame );

    aFrame->GetCanvas()->Refresh();
}

/** The names read closed: an array of names, each a net of this board (never the unconnected net). */
std::optional<std::vector<int>> readNets( BOARD* aBoard, const std::string& aNames )
{
    json names = json::parse( aNames, nullptr, false );

    if( names.is_discarded() || !names.is_array() )
        return std::nullopt;

    std::vector<int> codes;

    for( const json& name : names )
    {
        if( !name.is_string() || name.get<std::string>().empty() )
            return std::nullopt;

        NETINFO_ITEM* net = aBoard->FindNet( wxString::FromUTF8( name.get<std::string>() ) );

        if( !net || net->GetNetCode() <= 0 )
            return std::nullopt;

        if( std::find( codes.begin(), codes.end(), net->GetNetCode() ) == codes.end() )
            codes.push_back( net->GetNetCode() );
    }

    return codes;
}

/**
 * The highlight as KiCad's own Nets panel sets it (APPEARANCE_CONTROLS::onNetContextMenu,
 * ID_HIGHLIGHT_NET: the highlightNet action with the net's code), several nets as KiCad's
 * multi highlight does (BOARD_INSPECTION_TOOL::highlightNet with a selection of several nets),
 * none through KiCad's Clear Net Highlighting.
 */
void highlight( PCB_EDIT_FRAME* aFrame, const std::vector<int>& aCodes )
{
    TOOL_MANAGER* tools = aFrame->GetToolManager();

    if( aCodes.empty() )
    {
        tools->RunAction( PCB_ACTIONS::clearHighlight );
    }
    else if( aCodes.size() == 1 )
    {
        tools->RunAction( PCB_ACTIONS::highlightNet, aCodes.front() );
    }
    else
    {
        BOARD*        board = aFrame->GetBoard();
        std::set<int> codes( aCodes.begin(), aCodes.end() );

        renderSettings( aFrame )->SetHighlight( codes );
        board->ResetNetHighLight();

        for( int code : codes )
            board->SetHighLightNet( code, true );

        board->HighLightON();
        aFrame->GetCanvas()->GetView()->UpdateAllLayersColor();
    }

    aFrame->GetCanvas()->Refresh();
}
} // namespace objects

std::string boardObjectsGet()
{
    PCB_EDIT_FRAME* fr = pcbFrame();

    if( !fr || !fr->GetBoard() )
        return "";

    return objects::stateJson( fr ).dump();
}

bool boardObjectsSet( std::string aPatch )
{
    PCB_EDIT_FRAME* fr = pcbFrame();

    if( !fr || !fr->GetBoard() )
        return false;

    std::optional<std::vector<objects::CHANGE>> changes = objects::readPatch( aPatch );

    if( !changes )
        return false;

    pcbjam_collab::runOnCoroutine( fr, [fr, c = std::move( *changes )]() { objects::apply( fr, c ); } );
    return true;
}

bool boardNetsHighlight( std::string aNames )
{
    PCB_EDIT_FRAME* fr = pcbFrame();

    if( !fr || !fr->GetBoard() )
        return false;

    std::optional<std::vector<int>> codes = objects::readNets( fr->GetBoard(), aNames );

    if( !codes )
        return false;

    pcbjam_collab::runOnCoroutine( fr, [fr, c = std::move( *codes )]() { objects::highlight( fr, c ); } );
    return true;
}
} // namespace cc_e14

EMSCRIPTEN_BINDINGS( cc_e14_objects_pcb )
{
    emscripten::function( "kicadBoardObjectsGet", &cc_e14::boardObjectsGet );
    emscripten::function( "kicadBoardObjectsSet", &cc_e14::boardObjectsSet );
    emscripten::function( "kicadBoardNetsHighlight", &cc_e14::boardNetsHighlight );
}
