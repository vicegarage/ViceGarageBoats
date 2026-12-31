-- The menu of the boat shops (shop.h), drawn as the game draws its own Pay 'n' Spray's: every place and size below was measured on that
-- menu. The plugin holds the boat and the camera, knows the prices and does the work; this script draws what it sends (shop_wire.h) and
-- sends back what was chosen. ViceGarageBoats writes this file into VISE's scripts folder and takes it away again.
local V = 1
local ev = vise.events

local function say(s: string) vise.log("ViceGarageBoats' shop menu: " .. s) end

local hasKit, UI = pcall(require, "ui_kit")
if not hasKit then
    say("VISE's UI kit (scripts\\lib) is missing: " .. tostring(UI))
    return
end
local Draw, Input = UI.draw, UI.input
-- letters >>
-- Letters the kit's font lacks (Chinese, Cyrillic) are in ONE picture for all scripts, made by VISE. One more letter: a new picture, and the
-- old one is gone at once; text drawn with it that is still on its way to the screen stops the game then. So no script of ours asks while any of
-- them draws such text: it tells the others, all leave those texts out for some frames, then it asks, and they are back with the new picture.
-- Also the kit's own text() and measure() ask for a letter they don't know: ours stand in front of them. Nothing of this happens in a
-- language without such letters. These lines are the same in every script of the ViceGarage family (tools/letters.luau, letters.py).
local Letters: any = { need = function(_t: any) end, tick = function(_dt: number, _framed: boolean) end }
if UI and UI.need_text and UI.text_ready then
    local HUSH, MOST = 5, 900  -- frames: without such text before a letter is asked for; for a picture that never comes
    local kit, bus, me = Draw, vise.events, tostring({})
    local given: { [string]: boolean } = {}  -- there, or asked for once: a letter Windows has no font for is not waited for again
    local known = 0
    local wanted: { string } = {}
    local busy: { [string]: number } = {}    -- the other scripts that are at it -> frames until we stop believing it
    local stage, left, stale = "", 0, 0

    local function high(s: any): boolean return type(s) == "string" and string.find(s, "[\196-\255]") ~= nil end
    local function tell(on: boolean) bus.emit("vicegarage.letters", { who = me, busy = on }) end
    local function collect(v: any)
        if type(v) == "table" then
            for _, x in pairs(v) do collect(x) end
        elseif high(v) and not given[v] and not UI.text_ready(v) then
            given[v] = true
            table.insert(wanted, v)
        end
    end
    -- Every text in it that may be drawn: before it is.
    function Letters.need(t: any)
        collect(t)
        if #wanted > 0 and stage == "" then
            stage, left = "hush", HUSH
            tell(true)
        end
    end
    -- Every frame. framed: the script runs the kit's frame itself in this one.
    function Letters.tick(dt: number, framed: boolean)
        for who, n in pairs(busy) do busy[who] = if n > 1 then n - 1 else nil end
        stale = if UI.text_ready() then 0 else stale + 1
        if stage == "" then return end
        left -= 1
        if stage == "hush" and left <= 0 then
            pcall(UI.need_text, table.concat(wanted))
            table.clear(wanted)
            stage, left = "make", MOST
        elseif stage == "make" and (left <= 0 or UI.text_ready()) then
            if #wanted > 0 then
                stage, left = "hush", 1  -- more came meanwhile: the others are still quiet
            else
                stage = ""
                tell(false)
            end
        end
        if not framed then  -- the kit looks for its new picture at the start of a frame
            kit.begin_frame(dt)
            kit.end_frame()
        end
    end
    local function hidden(s: any): boolean
        if not high(s) then return false end
        if not given[s] then
            if UI.text_ready(s) then
                known += 1
                if known > 3000 then table.clear(given) known = 0 end
                given[s] = true
            else
                Letters.need({ s })
            end
        end
        return stage ~= "" or next(busy) ~= nil or (stale > 0 and stale < MOST)
    end
    bus.on("vicegarage.letters", function(p: any)
        if type(p) ~= "table" or type(p.who) ~= "string" or p.who == me then return end
        busy[p.who] = if p.busy == true then MOST + 60 else nil
    end)
    Draw = setmetatable({
        text = function(s: string, x: number, y: number, o: any): (number, number)
            if hidden(s) then
                local size = o and o.size or 16
                return size * #s / 3, size
            end
            return kit.text(s, x, y, o)
        end,
        measure = function(s: string, size: number, ...): any
            if hidden(s) then return size * #s / 3 end
            return kit.measure(s, size, ...)
        end,
    }, { __index = kit }) :: any
end
-- letters <<

-- The menu's own texts in the game's language: the plugin sends those it has.
local ours: any = {}
local function T(s: string): string return ours[s] or s end

-- Enter, Backspace and the arrows of our own. Every other key is the player's: it comes through the game's controls (listen), whatever it was
-- rebound to. The names are those of the launchers' keys, until the first press shows another.
Input.bind("accept", { "RETURN" }, nil, "Shift")
Input.bind("back", { "BACK" }, nil, "R")
Input.bind("tab_left", {}, nil, "Tab")
Input.bind("tab_right", {}, nil, "Q")
Input.bind("extra", {}, nil, "C")

-- Measured in a picture 1280 x 720; the kit's screen is 1080 high.
local function u(n: number): number return n * 1.5 end
local function right(n: number): number return Draw.width() - u(1280 - n) end

local WHITE, INK = { 249, 249, 249, 1 }, { 26, 26, 34, 1 }
local OFF, NIGHT = { 249, 249, 249, 0.5 }, { 31, 32, 44, 1 }
local LILAC = { 190, 130, 250, 1 }
-- The game reads its own controls under the menu: they are off while it is open. Keyboard and pad are read past them.
-- The last one is INPUT_REVEAL_HUD: Down on the pad brought the game's own money up over the bank's (B-113).
local GAME_KEYS = {
    0x911CB09E, 0x0DC15ADD, 0x6319DB71, 0x4403F97F, 0xB1DA5574, 0x05CA7C52, 0xAD7FCC5B, 0x1AF81D9E, 0xA65EBAB4, 0x65F9EC5B, 0x82A9B758,
    0xDEB34313, 0x43DBF61F, 0x37933367, 0xC7B5340A, 0x308588E6, 0x22A3B800, 0x156F7119, 0xFBD7B3E6, 0xA4DB0458, 0x6DB8C62F, 0xD596CFB0,
    0x771D6E13, 0x7C0162C0, 0xCBD5B26E, 0xE624C062, 0xE885EF16, 0x110AD1D2, 0x91E9231C, 0x17BEC168, 0xCF8A4ECA,
}
local SHOWN = 8  -- rows at once

local state: any = nil    -- what the plugin sent
local menu: any = nil     -- the open screen
-- The tabs, as the car mod shops have them; then a page under one of them (Respray, Engine ...), which the plugin calls list 5.
local waited = 0  -- frames the menu has been waiting for the plugin
local TABS = { "SERVICES", "COSMETICS", "BODYWORK", "PERFORMANCE", "STORED BOATS" }
local PAGE = 6
local LIST = { 1, 2, 6, 3, 4, 5 }  -- the plugin's number for each tab's list (Bodywork came later: 6)
local tab, from, at, first = 1, 1, { 1, 1, 1, 1, 1, 1 }, { 1, 1, 1, 1, 1, 1 }  -- from: the tab a page was opened on
local shownPage, hovered = "", ""
local wasAt = {}  -- a page's name -> the row chosen on it when a page under it opened: back there, it is chosen again
local page = 1            -- of the card at the lower right: the name, the bars, the facts
local leafed: number? = nil  -- the card's page from before the Performance tab, which shows the bars

local function send(what: string, more: any?)
    local m: any = more or {}
    m.v, m.what = V, what
    ev.emit("vicegarage.boatshop.do", m)
end

local function alpha(c: any, a: number): any return { c[1], c[2], c[3], (c[4] or 1) * a } end

-- Capitals of that height with their top at y.
local function words(t: string, x: number, y: number, cap: number, face: string, c: any, align: string?): number
    local size = Draw.cap_size(u(cap), face)
    Draw.text(t, x, u(y), { size = size, face = face, color = c, align = align, capline = true })
    return Draw.measure(t, size, face)
end

-- Our own picture (tools/make-shop-art.ps1): digits of 60 x 84 in cells of 76 x 120, and the signs below them, 120 x 120 each.
local CELLS = { ["$"] = 10, [","] = 11, ["+"] = 12 }
local SIGNS = { bank = 0, badge = 1, boat = 2, ring = 3 }
local function art(x: number, y: number, w: number, h: number, c: any, uv: any): boolean
    local p = Draw.picture(ART)
    if p == nil then return false end
    Draw.image(p, x, y, w, h, c, uv)
    return true
end
local function sign(name: string, x: number, y: number, side: number, c: any): boolean  -- its middle at x, y (screen units)
    local n = SIGNS[name]
    return art(x - side / 2, y - side / 2, side, side, c, { n * 120 / 1024, 128 / 256, (n * 120 + 120) / 1024, 248 / 256 })
end
-- A key as the game shows it: a white cap with its name; a button on a pad.
local PAD = { accept = "btn_a", back = "btn_b", tab_left = "btn_lb", tab_right = "btn_rb", extra = "btn_y", up = "btn_dpad_up", across = "btn_dpad_right" }
local function key(action: string, x: number, y: number, off: boolean?, ring: boolean?)
    local side = u(20)
    if Input.state.device == "pad" then
        if not PAD[action] then return end
        local w, h = Draw.button_size(PAD[action], side)
        Draw.icon(PAD[action], x + (side - w) / 2, u(y) + (side - h) / 2, w, h, if off then OFF else nil)
        return
    end
    if ring then
        sign("ring", x + side / 2, u(y) + side / 2, u(28), { 150, 150, 154, 1 })
    end
    Draw.round_rect(x, u(y), side, side, u(4), if off then { 130, 130, 136, 1 } else WHITE)
    local name = if action == "up" then "↑↓" elseif action == "across" then "←→" else Input.name(action)  -- as the car shops show them
    local cap = if #name > 1 then 5.5 else 10
    words(name, x + side / 2, y + 10 - cap / 2, cap, "bold", INK, "center")
end

-- The tabs: straight at the outer ends, slanted by 3 where they meet, the one that is not chosen with a thin line round it.
local SLANT = 3
local function wedge(n: number, x: number, y: number, h: number, c: any)  -- 0: a right end that begins at x; 1: a left end; 2: its line
    local x0 = 480 + n * 40
    art(x - u(1), y, u(5), h, c, { x0 / 1024, 128.5 / 256, (x0 + 40) / 1024, 247.5 / 256 })
end
local LINE, DIM = { 249, 249, 249, 0.3 }, { 74, 74, 84, 0.6 }
local function tabs()
    key("tab_left", u(22), 52.5)
    local x, y, h, thin = math.floor(u(54)), math.floor(u(51.5)), math.floor(u(22.6)), 1.4
    local names = TABS
    for i, name in ipairs(names) do
        name = T(name)
        local size = Draw.cap_size(u(12.5), "condensed")
        local w = math.floor(Draw.measure(name, size, "condensed") + u(20))
        local on = i == tab
        local c = if on then WHITE else DIM
        local left, wide = x, w
        if i > 1 then
            wedge(1, x, y, h, c)
            left += u(SLANT)
        end
        Draw.rect(left, y, wide, h, c)
        if i < #names then wedge(0, left + wide, y, h, c) end
        if not on then
            local l0, r0 = if i > 1 then x else left, left + wide
            Draw.rect(left, y, wide + (if i < #names then u(SLANT) else 0), thin, LINE)
            Draw.rect(l0, y + h - thin, r0 - l0, thin, LINE)
            if i > 1 then wedge(2, x, y, h, LINE) else Draw.rect(left, y, thin, h, LINE) end
            if i < #names then wedge(2, r0, y, h, LINE) else Draw.rect(r0 - thin, y, thin, h, LINE) end
        end
        words(name, left + u(if i > 1 then 9 else 11), 57, 12.5, "condensed", if on then INK else WHITE)
        x = left + wide + u(1.5)
    end
    key("tab_right", x + u(9.5), 52.5)
end

-- A sum in the game's fat digits, `high` tall; align right: it ends at x.
local function sum(t: string, x: number, y: number, high: number, c: any, align: string?)
    local k = u(high) / 84
    local step = { [","] = 34, [" "] = 26 }
    local w = 0
    for ch in string.gmatch(t, ".") do w += (step[ch] or 66) * k end
    if align == "right" then x -= w - 6 * k end
    for ch in string.gmatch(t, ".") do
        local cell = CELLS[ch] or tonumber(ch)
        if cell and not art(x - 8 * k, u(y) - 16 * k, 76 * k, 120 * k, c, { cell * 76 / 1024, 0, (cell * 76 + 76) / 1024, 120 / 256 }) then
            words(ch, x, y, high, "heavy", c)
        end
        x += (step[ch] or 66) * k
    end
end

local function money(row: any)
    local dim = row ~= nil and row.short == true
    sum("$" .. tostring(state.bank), right(1229), 23, 14, if dim then { 150, 150, 154, 1 } else WHITE, "right")
    sign("badge", right(1247.3), u(29.8), u(23.5), if dim then { 150, 150, 150, 1 } else { 255, 255, 255, 1 })
    sign("bank", right(1247.3), u(29.8), u(11.5), if dim then alpha(LILAC, 0.55) else LILAC)
end

-- The game's own speedboat, from the set its map icons and its car icon in the pay and spray come from; ours where the game has none.
local BLIPS, SPEEDBOAT = "0x6D1CC0F2D54799BB", "blip_boat_hire" -- vise-validate: ignore; the key of a texture set
local function boatIcon(x: number, y: number, side: number, c: any)
    local g = vise and (vise :: any).gameui
    local ok, there = false, nil
    if type(g) == "table" and type(g.texture_set) == "function" then ok, there = pcall(g.texture_set, BLIPS) end
    if ok and there == true then
        Draw.image({ key = BLIPS, name = SPEEDBOAT }, x - side / 2, y - side / 2, side, side, c)
    else
        sign("boat", x, y, side, c)
    end
end

local function marks(kind: string, x: number, y: number, on: boolean, off: boolean)
    if kind == "check" then
        Draw.shape("circle", x - u(11), y - u(11), u(22), u(22), INK)
        Draw.shape("circle", x - u(9.5), y - u(9.5), u(19), u(19), WHITE)
        Draw.shape("check", x - u(6.5), y - u(6.5), u(13), u(13), INK)
    elseif kind == "lock" then
        Draw.icon("lock", x - u(11), y - u(11), u(22), u(22), if on then { 40, 40, 48, 1 } else { 249, 249, 249, 0.75 })
    elseif kind == "boat" then
        boatIcon(x, y, u(23), { 30, 246, 214, if off then 0.5 else 1 })
    end
end

local function list(rows: any)
    local sel = at[tab]
    local n = #rows
    if n == 0 then
        words(if tab == PAGE then T("Nothing here for this boat.") elseif tab == 5 then T("You have no registered boats.") elseif tab == 3 then T("This boat comes one way only.") else "", u(33), 120, 12.1, "plain", OFF)
        return
    end
    if sel < first[tab] then first[tab] = sel elseif sel > first[tab] + SHOWN - 1 then first[tab] = sel - SHOWN + 1 end
    first[tab] = math.clamp(first[tab], 1, math.max(1, n - SHOWN + 1))
    for i = first[tab], math.min(n, first[tab] + SHOWN - 1) do
        local r = rows[i]
        local top = u(105.5 + (i - first[tab]) * 41.7)
        local h = u(41.7)
        local on = i == sel
        if on then
            Draw.rect(u(22), top, u(162), h, { 249, 249, 249, if r.off then 0.9 else 1 })
            Draw.rect(u(184), top, u(163), h, { 120, 120, 126, 0.75 })
            Draw.shape("fade_right", u(184), top, u(163), h, { 249, 249, 249, if r.off then 0.9 else 1 })
            Draw.rect(u(22), top + h - u(1), u(325), u(1), { 249, 249, 249, 0.5 })
        else
            Draw.rect(u(22), top + h - u(1), u(163), u(1), { 249, 249, 249, 0.25 })
            Draw.shape("fade_right", u(185), top + h - u(1), u(162), u(1), { 249, 249, 249, 0.25 })
        end
        local c = if on then (if r.off then { 110, 110, 118, 1 } else INK) else (if r.off then { 249, 249, 249, 0.6 } else WHITE)
        local size = Draw.cap_size(u(12.1), "plain")
        Draw.text(tostring(r.label), u(33), top + h / 2 - u(6), { size = size, face = "plain", color = c, capline = true, max_width = u(270) })
        if r.icon and r.icon ~= "" then marks(r.icon, u(325), top + h / 2, on, r.off == true) end
        local rgb = tonumber(r.rgb)
        if rgb then  -- a paint: a little square of it, left of the mark
            local x = u(if r.icon and r.icon ~= "" then 290 else 312)
            Draw.rect(x - u(1), top + h / 2 - u(10), u(22), u(20), if on then INK else { 249, 249, 249, 0.6 })
            Draw.rect(x, top + h / 2 - u(9), u(20), u(18), { (rgb // 65536) % 256, (rgb // 256) % 256, rgb % 256, 1 })
        end
    end
    if n > SHOWN then
        local all = u(SHOWN * 41.7)
        local bar = all * SHOWN / n
        Draw.rect(u(352), u(105.5) + (all - bar) * (first[tab] - 1) / (n - SHOWN), u(5), bar, { 249, 249, 249, 0.3 })
        words(tostring(sel) .. "  /  " .. tostring(n), u(23), 459, 12, "plain", { 249, 249, 249, 0.75 })
    end
end

local function detail(r: any)
    local head, about, status = tostring(r.title or r.label or ""), tostring(r.desc or ""), tostring(r.status or "")
    local price = tostring(r.price or "")
    local down = if status == "" then 39 else 0  -- without a line of status all of it stands lower
    if price ~= "" then
        local y = if head ~= "" or about ~= "" then 576 + down else 618
        sign("bank", u(35), u(y + 11), u(26.5), LILAC)
        sum((if r.gain then "+ " else "") .. price, u(54.5), y + 0.5, 20.4, if r.short then { 108, 108, 108, 1 } else WHITE)
    end
    if head ~= "" then words(string.upper(head), u(22), 611.5 + down, 17, "condensed", WHITE) end
    if about ~= "" then words(about, u(22), 645 + down, 12.1, "plain", { 249, 249, 249, 0.92 }) end
    if status == "" then return end
    Draw.rect(u(22), u(668), u(250), u(1), { 249, 249, 249, 0.3 })
    Draw.shape("fade_right", u(272), u(668), u(250), u(1), { 249, 249, 249, 0.3 })
    local x = 28
    if r.sign and r.sign ~= "" then
        if r.sign == "lock" then Draw.icon("lock", u(22), u(680), u(20), u(20), { 249, 249, 249, 0.75 })
        elseif r.sign == "check" then marks("check", u(32), u(690), false, false)
        else marks(r.sign, u(32), u(690), false, false) end
        x = 49
    end
    words(status, u(x), 683.5, 12.1, "plain", { 249, 249, 249, 0.92 })
end

local function rowsNow(): any
    local lists = { state.services, state.cosmetics, state.bodywork, state.performance, state.stored, state.sub }
    return lists[tab] or {}
end

-- The card of the boat. C leafs through its pages, as in the game's own shop; a page without anything on it is left out.
local GAIN, LOSS = { 92, 224, 128, 1 }, { 236, 88, 80, 1 }
local PANEL, GLASS = { 31, 31, 42, 0.97 }, { 52, 50, 50, 0.9 }
local function pages(): any
    local all = { "name" }
    if #(state.bars or {}) > 0 then table.insert(all, "bars") end
    if #(state.facts or {}) > 0 then table.insert(all, "facts") end
    return all
end
local function card()
    local all = pages()
    -- Performance and its pages open with the bars (C still leafs on); elsewhere the card is again as it was.
    local fast = TABS[if tab == PAGE then from else tab] == "PERFORMANCE"
    if fast and not leafed then
        leafed = page
        page = table.find(all, "bars") or page
    elseif not fast and leafed then
        page, leafed = leafed, nil
    end
    page = math.clamp(page, 1, #all)
    local kind = all[page]
    -- On an upgrade: the bars, whatever page the card is on, with what they would be with it.
    local r = if tab == PAGE then rowsNow()[at[tab]] else nil
    local would = if r and r.w1 then { tonumber(r.w1), tonumber(r.w2) } else nil
    if would and #(state.bars or {}) > 0 then kind = "bars" end
    local n = if kind == "bars" then #state.bars else #(state.facts or {})
    local top = if kind == "bars" then 661.5 - 31 - n * 40.8 - 9 - 48 elseif kind == "facts" then 661.5 - n * 32 - 7 - 48 else 613.5
    local left, wide = right(980), u(278.5)
    if #all > 1 then
        for i = 1, #all do
            local s = if i == page then 9 else 6.5
            Draw.shape("circle", right(1223 - (#all - i) * 13.3) - u(s / 2), u(top - 15 - s / 2), u(s), u(s), if i == page then WHITE else { 249, 249, 249, 0.6 })
        end
        key("extra", right(1238), top - 25.5)
    end
    Draw.rect(left, u(top), wide, u(48), PANEL)
    words(string.upper(tostring(state.make or "")), right(989), top + 9.5, 11, "condensed", { 249, 249, 249, 0.6 })
    words(string.upper(tostring(state.model or "")), right(989), top + 28.5, 11.5, "condensed", WHITE)
    local y = top + 48
    if kind == "bars" then
        Draw.rect(left, u(y), wide, u(n * 40.8 + 9), GLASS)
        for i, b in ipairs(state.bars) do
            local v = math.clamp((tonumber(b.value) or 0) / 100, 0, 1)
            local line = y + 14.5 + (i - 1) * 40.8
            words(string.upper(tostring(b.name)), right(988), line, 11.5, "condensed", WHITE)
            Draw.rect(right(1225.5), u(line - 4), u(23.5), u(20), PANEL)
            local new = if would and would[i] then math.clamp(would[i] / 100, 0, 1) else v
            local colour = if new > v + 0.001 then GAIN elseif new < v - 0.001 then LOSS else WHITE
            words(string.format("%.1f", new * 10), right(1247), line, 11.5, "condensed", WHITE, "right")
            if new ~= v then words(string.format("%s%.1f", if new > v then "+" else "-", math.abs(new - v) * 10), right(1220), line, 11.5, "condensed", colour, "right") end
            Draw.rect(right(988), u(line + 16), u(261), u(7), { 249, 249, 249, 0.35 })
            Draw.rect(right(988), u(line + 16), u(261) * v, u(7), WHITE)
            if new ~= v then Draw.rect(right(988) + u(261) * math.min(v, new), u(line + 16), u(261) * math.abs(new - v), u(7), colour) end
            Draw.rect(right(988) + u(261) * v - u(1), u(line + 13.5), u(2), u(12), WHITE)
        end
        y += n * 40.8 + 9
        Draw.rect(left, u(y), wide, u(31), PANEL)
        words(T("RATING"), right(988), y + 9.5, 11.5, "condensed", WHITE)
        local rating = tonumber(state.rating) or 0
        if would then rating = (would[1] + (would[2] or would[1])) / 2 end
        words(tostring(math.floor(rating)), right(1247), y + 9.5, 11.5, "condensed", WHITE, "right")
    elseif kind == "facts" then
        Draw.rect(left, u(y), wide, u(n * 32 + 7), GLASS)
        for i, f in ipairs(state.facts) do
            local line = y + 18 + (i - 1) * 32
            words(string.upper(tostring(f.name)), right(988), line, 11.5, "condensed", WHITE)
            words(string.upper(tostring(f.text)), right(1247), line, 11.5, "condensed", WHITE, "right")
            if i < n then Draw.rect(right(988), u(line + 21.5), u(261), u(1), { 249, 249, 249, 0.25 }) end
        end
    end
end

-- Respray as the car mod shops show it: the price, the colour's name and the paint type over a row of six swatches, the groups as tabs
-- under it, and the keys for the paint type, buying and going back at the lower right.
local SWATCHES = 6

-- What a paint type looks like on its swatch: the car mod shops draw the sheen, the brush strokes or the flakes over the colour. Ours are
-- drawn by tools/make-finish-art.py: cells of 160 in a picture 1024 x 512, six in a row; a finish is a list of {cell, tint}, one drawn over the other.
-- tint: nil white; "pale", "turned": made from the paint's own colour.
local FINISH: any = {
    ["Gloss"] = { { 0 } },
    ["Smooth Gloss"] = { { 1 } },
    ["Solid Matte"] = { { 2 } },
    ["Solid Satin"] = { { 3 } },
    ["Solid Metallic"] = { { 4 } },
    ["Premium Metallic"] = { { 5 } },
    ["Matte Metallic"] = { { 6 } },
    ["Satin Metallic"] = { { 7 } },
    ["Pearlescent"] = { { 8, "pale" }, { 1 } },
    ["Flip"] = { { 9, "turned" }, { 1 } },
    ["Fine Flake Glitter"] = { { 10 } },
    ["Medium Flake Glitter"] = { { 11 } },
    ["Large Flake Glitter"] = { { 12 } },
    ["Fine Flake Glitter Flip"] = { { 9, "turned" }, { 10 } },
    ["Medium Flake Glitter Flip"] = { { 9, "turned" }, { 11 } },
    ["Large Flake Glitter Flip"] = { { 9, "turned" }, { 12 } },
    ["Brushed Metal"] = { { 13 } },
    ["Chrome"] = { { 14 } },
}
local function tinted(c: any, how: string?): any
    if how == "pale" then return { 128 + c[1] / 2, 128 + c[2] / 2, 128 + c[3] / 2, 1 } end
    if how == "turned" then  -- the colour a third of the way round the wheel, light
        local r, g, b = c[1] * 0.35 + c[3] * 0.65, c[2] * 0.35 + c[1] * 0.65, c[3] * 0.35 + c[2] * 0.65
        return { 70 + r * 0.72, 70 + g * 0.72, 70 + b * 0.72, 1 }
    end
    return WHITE
end
local function finish(kind: string, x: number, y: number, side: number, c: any)
    local p = if MORE then Draw.picture(MORE) else nil
    local layers = FINISH[kind]
    if p == nil or layers == nil then
        Draw.shape("fade_down", x, y, side, side / 2, { 255, 255, 255, 0.12 })
        return
    end
    for _, l in layers do
        local cx, cy = l[1] % 6 * 170 + 2, l[1] // 6 * 170 + 2
        Draw.image(p, x, y, side, side, tinted(c, l[2]), { cx / 1024, cy / 512, (cx + 160) / 1024, (cy + 160) / 512 })
    end
end

-- The colour groups: slanted tabs that run out in front of the key at the right end, the chosen one always whole in sight.
local slid = 0
local function groups()
    local names, sel = state.groups or {}, (tonumber(state.group) or 0) + 1
    if #names == 0 then return end
    local y, h, thin, x0, x1 = u(640), u(22), 1.4, u(54), u(470)
    local size = Draw.cap_size(u(11), "condensed")
    local at0, wide = {}, {}
    local x = 0
    for i, g in ipairs(names) do
        at0[i], wide[i] = x, math.floor(Draw.measure(string.upper(tostring(g)), size, "condensed") + u(17))
        x += wide[i] + u(SLANT + 1)
    end
    if at0[sel] - slid < 0 then slid = at0[sel] end
    if at0[sel] + wide[sel] + u(SLANT + 22) - slid > x1 - x0 and sel < #names then slid = at0[sel] + wide[sel] + u(SLANT + 22) - (x1 - x0) end
    slid = math.clamp(slid, 0, math.max(0, x - (x1 - x0)))
    key("tab_left", u(22), 641.5)
    Draw.clip({ x0, y - u(2), x1 - x0, h + u(4) })
    for i, g in ipairs(names) do
        local left, w, on = x0 + at0[i] - slid, wide[i], i == sel
        if left < x1 and left + w > x0 then
            if left + w > x1 - u(16) then Draw.fade_x(x0 - u(60), x1, u(30)) end
            local c = if on then WHITE else DIM
            wedge(1, left, y, h, c)
            Draw.rect(left + u(SLANT), y, w - u(SLANT), h, c)
            wedge(0, left + w, y, h, c)
            if not on then
                Draw.rect(left + u(SLANT), y, w, thin, LINE)
                Draw.rect(left, y + h - thin, w, thin, LINE)
                wedge(2, left, y, h, LINE)
                wedge(2, left + w, y, h, LINE)
            end
            words(string.upper(tostring(g)), left + u(10), 645.5, 11, "condensed", if on then INK else WHITE)
            Draw.fade_x()
        end
    end
    Draw.clip(nil)
    key("tab_right", u(478), 641.5)
end

local function swatches(rows: any)
    local n = #rows
    local sel = at[PAGE]
    local r = rows[sel]
    if r then
        if tostring(r.price or "") ~= "" then
            sign("bank", u(35), u(460), u(26.5), LILAC)
            sum(tostring(r.price), u(54.5), 449.5, 20.4, if r.short then { 108, 108, 108, 1 } else WHITE)
        end
        words(string.upper(tostring(r.label or "")), u(22), 485, 15, "condensed", WHITE)
    end
    local types = tonumber(state.types) or 0
    if types > 0 then
        key("up", u(22), 512, false)
        words(string.upper(tostring(state.type or "")), u(48), 516, 12.5, "condensed", WHITE)
    end
    if sel < first[PAGE] then first[PAGE] = sel elseif sel > first[PAGE] + SWATCHES - 1 then first[PAGE] = sel - SWATCHES + 1 end
    first[PAGE] = math.clamp(first[PAGE], 1, math.max(1, n - SWATCHES + 1))
    for i = first[PAGE], math.min(n, first[PAGE] + SWATCHES - 1) do
        local x = u(22 + (i - first[PAGE]) * 80)
        local row = rows[i]
        local rgb = tonumber(row.rgb)
        local c = if rgb then { (rgb // 65536) % 256, (rgb // 256) % 256, rgb % 256, 1 } else { 120, 120, 128, 1 }
        if i == sel then Draw.rect(x - u(2), u(539), u(80), u(80), WHITE) else Draw.rect(x - u(1), u(540), u(78), u(78), { 249, 249, 249, 0.35 }) end
        Draw.rect(x, u(541), u(76), u(76), c)
        if rgb then finish(if types > 0 then tostring(state.finish or state.type) else "Gloss", x, u(541), u(76), c) else words(T("NONE"), x + u(38), 575, 10, "condensed", WHITE, "center") end
        if i == sel and types > 1 then  -- up and down change the paint type
            local p = if MORE then Draw.picture(MORE) else nil
            if p then Draw.image(p, x + u(5), u(592), u(20), u(20), WHITE, { 512 / 1024, 342 / 512, 672 / 1024, 502 / 512 }) end
        end
        if row.sign == "check" then marks("check", x + u(62), u(555), false, false) end
    end
    if first[PAGE] + SWATCHES - 1 < n then words(">", u(503), 572, 12, "condensed", WHITE) end
    if first[PAGE] > 1 then words("<", u(10), 572, 12, "condensed", WHITE) end
    words(tostring(sel) .. "  /  " .. tostring(n), u(494), 523, 11, "condensed", { 249, 249, 249, 0.75 }, "right")
    Draw.rect(u(22), u(627), u(476), u(3), { 249, 249, 249, 0.2 })
    if n > SWATCHES then Draw.rect(u(22) + u(476) * (first[PAGE] - 1) / n, u(627), u(476) * SWATCHES / n, u(3), { 249, 249, 249, 0.45 }) end  -- the part of them in sight
    groups()
    if r then
        if r.sign == "check" then marks("check", u(32), u(690), false, false) end
        words(tostring(r.status or ""), u(if r.sign == "check" then 49 else 22), 683.5, 12.1, "plain", { 249, 249, 249, 0.92 })
    end
end

-- A part's or an upgrade's page as the car mod shops show it: one choice at a time, its price and name, which of how many it is.
local function stepper(rows: any)
    local n = #rows
    local sel = at[PAGE]
    local r = rows[sel]
    if not r then return end
    local y = 618
    if tostring(r.desc or "") ~= "" then
        words(tostring(r.desc), u(22), 621, 12.1, "plain", { 249, 249, 249, 0.92 })
        y = 595
    end
    if tostring(r.price or "") ~= "" then
        sign("bank", u(35), u(y - 30), u(26.5), LILAC)
        sum(tostring(r.price), u(54.5), y - 40.5, 20.4, if r.short then { 108, 108, 108, 1 } else WHITE)
    end
    words(string.upper(tostring(r.label or "")), u(22), y - 5, 15, "condensed", WHITE)
    key("across", u(22), 644)
    words(tostring(sel) .. "  /  " .. tostring(n), u(53), 648, 12.5, "plain", { 249, 249, 249, 0.75 })
    Draw.rect(u(22), u(669), u(440), u(1), { 249, 249, 249, 0.25 })
    if r.sign == "check" then marks("check", u(32), u(690), false, false) end
    words(tostring(r.status or ""), u(if r.sign == "check" then 49 else 22), 683.5, 12.1, "plain", { 249, 249, 249, 0.92 })
end

local function corner(r: any)
    card()
    local x = right(1238)
    key("back", right(1234), 681.5, false, true)
    x = right(1226)
    x -= words(if tab == PAGE then T("BACK") else T("EXIT"), x, 685.5, 12.5, "condensed", WHITE, "right")
    local act = r and tostring(r.act or "") or ""
    if act ~= "" then
        key("accept", x - u(29), 681.5, r.off)
        x -= u(37.5) + words(act, x - u(37.5), 685.5, 12.5, "condensed", if r.off then OFF else WHITE, "right")
    end
    if tab == PAGE and state.swatch and (tonumber(state.types) or 0) > 1 then  -- the paint type, as the car mod shops show it
        key("up", x - u(29), 681.5)
        words(string.format("%s (%d/%d)", T("PAINT TYPE"), (tonumber(state.typeAt) or 0) + 1, tonumber(state.types) or 1), x - u(37.5), 685.5, 12.5, "condensed", WHITE, "right")
    end
end

-- Not every press reaches the kit through VISE: a PlayStation pad without SDL, and the keys of a mod that has them rebound (JF PC Native
-- Controls), reach the game alone. The game says "not pressed" of a control that is off. So each is on for the moment it is asked about,
-- here and not by the kit, which keeps its first answer of a frame, and off again before the game could act on it. Also while the
-- press that closed the menu lasts.
local READ = {
    up = { 0x911CB09E, 0x0DC15ADD, 0x6319DB71 }, down = { 0x4403F97F, 0xB1DA5574, 0x05CA7C52 },
    left = { 0xAD7FCC5B, 0x1AF81D9E, 0xA65EBAB4 }, right = { 0x65F9EC5B, 0x82A9B758, 0xDEB34313 },
    accept = { 0x43DBF61F, 0x37933367, 0xC7B5340A }, back = { 0x308588E6, 0x22A3B800, 0x156F7119 },
    extra = { 0xD596CFB0, 0x771D6E13, 0x7C0162C0 },
    tab_left = { 0xCBD5B26E, 0xE624C062, 0xE885EF16 }, tab_right = { 0x110AD1D2, 0x91E9231C, 0x17BEC168 },
}
local down: { [string]: boolean } = {}
local answers: { [string]: () -> boolean } = {}
for a in pairs(READ) do answers[a] = function(): boolean return down[a] == true end end
-- The key that made the game hear something, for the names on the menu's key caps: { VISE's name, ours }.
local TYPED = {
    { "SPACE", "Space" }, { "SHIFT", "Shift" }, { "RETURN", "Enter" }, { "BACK", "Bksp" }, { "TAB", "Tab" },
    { "Q", "Q" }, { "E", "E" }, { "R", "R" }, { "F", "F" }, { "C", "C" },
}
local typing = false
local function typed(action: string)
    typing = false
    local keys = (vise :: any).input
    if type(keys) ~= "table" then return end
    for _, k in ipairs(TYPED) do
        local ok, is = pcall(keys.is_down, k[1])
        if ok and is == true then
            typing = true
            Input.bind(action, nil, nil, k[2])
            return
        end
    end
end
-- The game has these controls on only while something of its own asks for them (seen in an aircraft: Down heard 0 of 22 times). So we ask for the
-- group its own car mod shops ask for, once when the menu opens, and give it back.
local group: number? = nil
local function ask()
    if type((vise :: any).native) ~= "table" then return end
    local ok, r = pcall((vise :: any).native.call, "0xFCF521ABE199E7EF", "u32,i32,u32->i32", 0x7685CCAB, 2, 0)  -- _ADD_CONTROL_REQUEST; vise-validate: ignore
    if ok and type(r) == "number" and r ~= 0 then group = r end
end
local function giveBack()
    if group then pcall((vise :: any).native.call, "0xB02B860C01D73770", "u32->b", group) end  -- _DEACTIVATE_CONTROL_REQUEST; vise-validate: ignore
    group = nil
end
local function listen()
    local natives = (vise :: any).native
    if type(natives) ~= "table" or not Input.use_game_controls then return end
    for a, list in pairs(READ) do
        local was = down[a]
        down[a] = false
        for _, h in ipairs(list) do
            pcall(natives.call, "0xA29B3EAACAEDDFDA", "i32,u32,b->", 0, h, true)  -- ENABLE_CONTROL_ACTION; vise-validate: ignore
            local ok, r = pcall(natives.call, "0x6A8DA5B50C5DE432", "i32,u32->b", 0, h)  -- IS_CONTROL_PRESSED; vise-validate: ignore
            if ok and r == true then down[a] = true end
        end
        if down[a] and not was then typed(a) end
    end
    Input.use_game_controls(answers)  -- each time: the kit puts its own in when it starts
end
local deaf = false  -- the game's controls are ours: the menu is open, or the press that closed it lasts

local screen = {}
function screen.update(_self: any, _dt: number): boolean
    if typing and next(down) ~= nil and Input.set_device then  -- a key the kit took for a pad's button: the caps stay keys
        for _, is in pairs(down) do
            if is then Input.set_device("keyboard") end
        end
    end
    if not state then return false end
    local rows = rowsNow()
    local n = #rows
    at[tab] = math.clamp(at[tab], 1, math.max(1, n))
    if state.busy then  -- the plugin is at work; should its answer get lost, the keys come back after about 4 seconds
        waited += 1
        if waited < 240 then return true end
    end
    if state.ask then  -- as the game's own shops ask
        if Input.pressed("accept") then send("row", { list = 1, id = "yes" }) elseif Input.pressed("back") then send("back") end
        return true
    end
    local swatch = tab == PAGE and state.swatch == true
    local across = swatch or (tab == PAGE and state.step == true)
    local before, after = (if across then "left" else "up"), (if across then "right" else "down")
    if Input.pressed(before) and n > 0 then at[tab] = (at[tab] - 2) % n + 1 end
    if Input.pressed(after) and n > 0 then at[tab] = at[tab] % n + 1 end
    if swatch then  -- the groups with Tab and Q, the paint type with up and down: the plugin sends their colours and prices
        local groups, types = #(state.groups or {}), tonumber(state.types) or 1
        local g, t = tonumber(state.group) or 0, tonumber(state.typeAt) or 0
        if Input.pressed("tab_left") and groups > 0 then send("group", { id = tostring((g - 1) % groups) }) at[PAGE] = 1 end
        if Input.pressed("tab_right") and groups > 0 then send("group", { id = tostring((g + 1) % groups) }) at[PAGE] = 1 end
        if Input.pressed("up") and types > 1 then send("type", { id = tostring((t - 1) % types) }) end
        if Input.pressed("down") and types > 1 then send("type", { id = tostring((t + 1) % types) }) end
    elseif tab ~= PAGE then
        if Input.pressed("tab_left") then tab = (tab - 2) % #TABS + 1 end
        if Input.pressed("tab_right") then tab = tab % #TABS + 1 end
    end
    if Input.pressed("extra") then page = page % #pages() + 1 end
    if Input.pressed("back") then send(if tab == PAGE then "back" else "exit") return true end
    local r = rowsNow()[at[tab]]
    if tab == PAGE and r and tostring(r.id) ~= hovered then  -- the plugin shows it on the boat
        hovered = tostring(r.id)
        send("hover", { id = r.id })
    end
    if Input.pressed("accept") and r and not r.off and tostring(r.act or "") ~= "" then
        send("row", { list = LIST[tab], id = r.id })
    end
    return true
end
function screen.draw(_self: any, _top: boolean)
    if not state then return end
    local rows = rowsNow()
    local r = rows[at[tab]]
    Draw.rect(0, 0, u(120), Draw.height(), alpha(NIGHT, 0.96))
    Draw.shape("fade_right", u(120), 0, u(330), Draw.height(), alpha(NIGHT, 0.96))
    if tab == PAGE then  -- as the game's own: where it is, small, over the page's name
        local tall = if string.find(T(TABS[from] or "") .. T(tostring(state.page)), "[\227-\237]") then 3 else 0  -- Chinese, Japanese and Korean signs fill their whole line
        words(T(TABS[from] or "") .. " /" .. (if tostring(state.under or "") ~= "" then " " .. string.upper(tostring(state.under)) .. " /" else ""), u(22), 22.5 - tall, 12.5, "condensed", OFF)
        words(string.upper(tostring(state.page)), u(22), 38 + tall, 17, "condensed", WHITE)
    else
        words(string.upper(tostring(state.title)), u(22), 22.5, 17, "condensed", WHITE)
        tabs()
    end
    local swatch = tab == PAGE and state.swatch == true
    local step = tab == PAGE and state.step == true
    if not swatch and not step then list(rows) end
    -- dark towards the bottom, as it is in the game's own dim halls (a picture of ours can't: it is see-through or not, nothing between)
    Draw.shape("fade_down", 0, u(500), right(1280), Draw.height() - u(500), { 12, 11, 14, 0.94 }, 180)
    if swatch then swatches(rows) elseif step then stepper(rows) elseif r then detail(r) end
    money(r)
    if state.ask then
        Draw.rect(0, 0, right(1280), Draw.height(), { 12, 11, 14, 0.6 })
        local mid = right(1280) / 2
        Draw.rect(mid - u(190), u(290), u(380), u(130), alpha(NIGHT, 0.98))
        words(tostring(state.ask), mid, 315, 17, "condensed", WHITE, "center")
        words(T("This can't be undone."), mid, 347, 12.1, "plain", { 249, 249, 249, 0.92 }, "center")
        key("accept", mid - u(75), 382)
        words(T("YES"), mid - u(48), 386, 12.5, "condensed", WHITE)
        key("back", mid + u(25), 382, false, true)
        words(T("NO"), mid + u(56), 386, 12.5, "condensed", WHITE)
        return
    end
    corner(r)
end

local function close()
    if menu then
        UI.unfocus(menu)
        menu = nil
    end
    state, shownPage, hovered = nil, "", ""
end

-- A page of choices opens on the one the boat has, as the car mod shops' do.
local function applied(rows: any): number
    for i, r in ipairs(rows or {}) do
        if r.sign == "check" then return i end
    end
    return 1
end
ev.on("vicegarage.boatshop.state", function(p: any)
    if type(p) ~= "table" or (tonumber(p.v) or 0) ~= V then return end
    if p.open ~= true then return close() end
    waited = 0
    if type(p.all) == "table" and type(p.sub) == "table" then  -- what most rows of the page have, sent once
        for _, r in p.sub do
            for k, v in p.all do
                if r[k] == nil then r[k] = v end
            end
        end
    end
    state = p
    Letters.need(p)
    local now = tostring(p.key or p.page or "")
    if now ~= shownPage then  -- a page opened (from the top) or closed (back to Services)
        if shownPage ~= "" then wasAt[shownPage] = at[PAGE] end
        shownPage, hovered = now, ""
        if now ~= "" then
            if tab ~= PAGE then from = tab end
            tab, at[PAGE], first[PAGE] = PAGE, (if p.swatch or p.step then applied(p.sub) else wasAt[now] or 1), 1
            slid = 0
        else
            tab = from
        end
    end
    if not menu then
        tab, from, at, first, page = (if now ~= "" then PAGE else 1), 1, { 1, 1, 1, 1, 1, 1 }, { 1, 1, 1, 1, 1, 1 }, 1
        leafed = nil
        menu = screen
        if not group then ask() end
        listen()  -- so that the kit knows the press that opened the menu
        UI.focus(menu)
    end
end)
ev.on("vicegarage.boatshop.words", function(p: any)
    if type(p) ~= "table" or type(p.words) ~= "table" then return end
    ours = p.words
    Letters.need(ours)
end)
ev.on("vicegarage.boatshop.letters", function(p: any)  -- the boats' and makers' names, before the menu opens (shop.cpp)
    if type(p) == "table" then Letters.need(p.text) end
end)
ev.on("vicegarage.boatshop.ask", function() send("here") end)

vise.on_tick(function(dt: number)
    -- another script's menu took the controls: the shop closes with it
    if menu and not UI.is_open(menu) then
        menu, state = nil, nil
        send("exit")
    end
    if menu or deaf then listen() end
    Letters.tick(dt, true)
    UI.tick(dt)
    if menu or deaf then
        local call = require("ui_kit_draw").native_call
        if not pcall(call, "PAD::DISABLE_ALL_CONTROL_ACTIONS", "i32->", 0) then
            for _, h in ipairs(GAME_KEYS) do pcall(call, "PAD::DISABLE_CONTROL_ACTION", "i32,u32,b->", 0, h, false) end
        end
        deaf = menu ~= nil or down.accept == true or down.back == true
        if not deaf then table.clear(down) end
    end
    if group and not menu and not deaf then giveBack() end  -- however it was closed: left on, the phone and the car would keep the menu's controls
end)
vise.on_unload(function(_why: string) close() giveBack() end)
send("here")
