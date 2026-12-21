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

Input.bind("accept", { "SHIFT", "RETURN" }, nil, "Shift")
Input.bind("back", { "R", "BACK" }, nil, "R")
Input.bind("tab_left", { "TAB" }, nil, "Tab")
Input.bind("tab_right", { "Q" }, nil, "Q")
Input.bind("extra", { "C" }, nil, "C")

-- Measured in a picture 1280 x 720; the kit's screen is 1080 high.
local function u(n: number): number return n * 1.5 end
local function right(n: number): number return Draw.width() - u(1280 - n) end

local WHITE, INK = { 249, 249, 249, 1 }, { 26, 26, 34, 1 }
local OFF, NIGHT = { 249, 249, 249, 0.5 }, { 31, 32, 44, 1 }
local LILAC = { 190, 130, 250, 1 }
-- The game reads its own controls under the menu: they are off while it is open. Keyboard and pad are read past them.
local GAME_KEYS = {
    0x911CB09E, 0x0DC15ADD, 0x6319DB71, 0x4403F97F, 0xB1DA5574, 0x05CA7C52, 0xAD7FCC5B, 0x1AF81D9E, 0xA65EBAB4, 0x65F9EC5B, 0x82A9B758,
    0xDEB34313, 0x43DBF61F, 0x37933367, 0xC7B5340A, 0x308588E6, 0x22A3B800, 0x156F7119, 0xFBD7B3E6, 0xA4DB0458, 0x6DB8C62F, 0xD596CFB0,
    0x771D6E13, 0x7C0162C0, 0xCBD5B26E, 0xE624C062, 0xE885EF16, 0x110AD1D2, 0x91E9231C, 0x17BEC168,
}
local SHOWN = 8  -- rows at once

local state: any = nil    -- what the plugin sent
local menu: any = nil     -- the open screen
local tab, at, first = 1, { 1, 1 }, { 1, 1 }
local page = 1            -- of the card at the lower right: the name, the bars, the facts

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
local PAD = { accept = "btn_a", back = "btn_b", tab_left = "btn_lb", tab_right = "btn_rb", extra = "btn_y" }
local function key(action: string, x: number, y: number, off: boolean?, ring: boolean?)
    local side = u(20)
    if Input.state.device == "pad" then
        local w, h = Draw.button_size(PAD[action], side)
        Draw.icon(PAD[action], x + (side - w) / 2, u(y) + (side - h) / 2, w, h, if off then OFF else nil)
        return
    end
    if ring then
        sign("ring", x + side / 2, u(y) + side / 2, u(28), { 150, 150, 154, 1 })
    end
    Draw.round_rect(x, u(y), side, side, u(4), if off then { 130, 130, 136, 1 } else WHITE)
    local name = Input.name(action)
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
    local names = { "SERVICES", "STORED BOATS" }
    for i, name in ipairs(names) do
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
        words("You have no registered boats.", u(33), 120, 12.1, "plain", OFF)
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
    end
    if n > SHOWN then
        local all = u(SHOWN * 41.7)
        local bar = all * SHOWN / n
        Draw.rect(u(352), u(105.5) + (all - bar) * (first[tab] - 1) / (n - SHOWN), u(5), bar, { 249, 249, 249, 0.3 })
        words(tostring(sel) .. "  /  " .. tostring(n), u(23), 459, 12, "plain", { 249, 249, 249, 0.75 })
    end
end

local function detail(r: any)
    local head, about, status = tostring(r.title or ""), tostring(r.desc or ""), tostring(r.status or "")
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

-- The card of the boat. C leafs through its pages, as in the game's own shop; a page without anything on it is left out.
local PANEL, GLASS = { 31, 31, 42, 0.97 }, { 52, 50, 50, 0.9 }
local function pages(): any
    local all = { "name" }
    if #(state.bars or {}) > 0 then table.insert(all, "bars") end
    if #(state.facts or {}) > 0 then table.insert(all, "facts") end
    return all
end
local function card()
    local all = pages()
    page = math.clamp(page, 1, #all)
    local kind = all[page]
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
            words(string.format("%.1f", v * 10), right(1247), line, 11.5, "condensed", WHITE, "right")
            Draw.rect(right(988), u(line + 16), u(261), u(7), { 249, 249, 249, 0.35 })
            Draw.rect(right(988), u(line + 16), u(261) * v, u(7), WHITE)
            Draw.rect(right(988) + u(261) * v - u(1), u(line + 13.5), u(2), u(12), WHITE)
        end
        y += n * 40.8 + 9
        Draw.rect(left, u(y), wide, u(31), PANEL)
        words("RATING", right(988), y + 9.5, 11.5, "condensed", WHITE)
        words(tostring(math.floor(tonumber(state.rating) or 0)), right(1247), y + 9.5, 11.5, "condensed", WHITE, "right")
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

local function corner(r: any)
    card()
    local x = right(1238)
    key("back", right(1234), 681.5, false, true)
    x = right(1226)
    x -= words("EXIT", x, 685.5, 12.5, "condensed", WHITE, "right")
    local act = r and tostring(r.act or "") or ""
    if act ~= "" then
        key("accept", x - u(29), 681.5, r.off)
        words(act, x - u(37.5), 685.5, 12.5, "condensed", if r.off then OFF else WHITE, "right")
    end
end

local function rowsNow(): any
    return (if tab == 1 then state.services else state.stored) or {}
end

local screen = {}
function screen.update(_self: any, _dt: number): boolean
    if not state then return false end
    local rows = rowsNow()
    local n = #rows
    at[tab] = math.clamp(at[tab], 1, math.max(1, n))
    if state.busy then return true end
    if Input.pressed("up") and n > 0 then at[tab] = (at[tab] - 2) % n + 1 end
    if Input.pressed("down") and n > 0 then at[tab] = at[tab] % n + 1 end
    if Input.pressed("tab_left") or Input.pressed("tab_right") then tab = 3 - tab end
    if Input.pressed("extra") then page = page % #pages() + 1 end
    if Input.pressed("back") then send("exit") return true end
    local r = rowsNow()[at[tab]]
    if Input.pressed("accept") and r and not r.off and tostring(r.act or "") ~= "" then
        send("row", { list = tab, id = r.id })
    end
    return true
end
function screen.draw(_self: any, _top: boolean)
    if not state then return end
    local rows = rowsNow()
    local r = rows[at[tab]]
    Draw.rect(0, 0, u(120), Draw.height(), alpha(NIGHT, 0.96))
    Draw.shape("fade_right", u(120), 0, u(330), Draw.height(), alpha(NIGHT, 0.96))
    words(string.upper(tostring(state.title)), u(22), 22.5, 17, "condensed", WHITE)
    tabs()
    list(rows)
    -- dark towards the bottom, as it is in the game's own dim halls (a picture of ours can't: it is see-through or not, nothing between)
    Draw.shape("fade_down", 0, u(500), right(1280), Draw.height() - u(500), { 12, 11, 14, 0.94 }, 180)
    if r then detail(r) end
    money(r)
    corner(r)
end

local function close()
    if menu then
        UI.unfocus(menu)
        menu = nil
    end
    state = nil
end

ev.on("vicegarage.boatshop.state", function(p: any)
    if type(p) ~= "table" or (tonumber(p.v) or 0) ~= V then return end
    if p.open ~= true then return close() end
    state = p
    if not menu then
        tab, at, first, page = 1, { 1, 1 }, { 1, 1 }, 1
        menu = screen
        UI.focus(menu)
    end
end)
ev.on("vicegarage.boatshop.ask", function() send("here") end)

vise.on_tick(function(dt: number)
    -- another script's menu took the controls: the shop closes with it
    if menu and not UI.is_open(menu) then
        menu, state = nil, nil
        send("exit")
    end
    if menu then
        local call = require("ui_kit_draw").native_call
        if not pcall(call, "PAD::DISABLE_ALL_CONTROL_ACTIONS", "i32->", 0) then
            for _, h in ipairs(GAME_KEYS) do pcall(call, "PAD::DISABLE_CONTROL_ACTION", "i32,u32,b->", 0, h, false) end
        end
    end
    UI.tick(dt)
end)
vise.on_unload(function(_why: string) close() end)
send("here")
