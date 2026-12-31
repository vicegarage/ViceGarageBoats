-- Boat Hoes, the phone's app for the player's boats (hoes.h): a tile, and an app drawn onto the display of the phone in the hand, laid out
-- as the game's own delivery app. The plugin knows the boats and brings the one that is ordered; this script draws and sends what was
-- chosen. ViceGarageBoats writes this file into VISE's scripts folder and takes it away again.
local V = 1
local ev = vise.events

local function say(s: string) vise.log("Boat Hoes: " .. s) end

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

-- The app's own texts in the game's language: the plugin sends those it has.
local ours: any = {}
local function T(s: string): string return ours[s] or s end
-- Enter, Backspace and the arrows of our own. Every other key is the player's: it comes through the game's controls (listen), whatever it was
-- rebound to.
Input.bind("accept", { "RETURN" }, nil, "Shift")
Input.bind("back", { "BACK" }, nil, "R")

local app: number? = nil
local picture: string? = nil
local backdrop: string? = nil -- the loading screen's picture (MORE): the girls with the boats; the sunset is drawn when it is missing
local wait = 0.0
local state: any = nil       -- what the plugin sent: the boats, the price
local open, asked = false, 0.0
local at, first = 1, 1       -- the boat chosen in the list, the first one shown
local page, row = false, 1   -- a boat's own page, and the row chosen on it
local since = 0.0            -- seconds since the app was opened
local hold = 0.0             -- the phone gets its buttons back this long after we close, so our Back does not close the phone too
local ordered: string? = nil -- the plugin's count of orders taken; when it changes the app closes and puts the phone away
local have: { [string]: boolean } = {} -- the boats ViceGaragePics has a picture of; empty without that mod, and all is drawn as before
local askedPics, answered = 0.0, true
local putAway = 0            -- frames left of pressing the phone's Back for the player (as the game's delivery app puts the phone away)

-- ViceGaragePics, when it is installed, answers with those of our boats it has a picture of (its share.h).
local function askPictures()
    local ids = {}
    for _, b in ipairs(state.boats) do table.insert(ids, tostring(b.id)) end
    if not answered then have = {} end -- the mod is gone, and its pictures with it
    answered = false
    if #ids > 0 then ev.emit("vicegarage.pictures.ask", { v = 1, ids = table.concat(ids, " ") }) end
end
local function send(what: string, id: string?) ev.emit("vicegarage.boathoes.do", { v = V, what = what, id = id or "" }) end

-- ---- the display of the phone in the hand ----
-- The phone shows a picture the game draws into. While the app is open it shows one of ours instead, and we draw into that.
local W, H = 690, 1206
local NATIVE = {
    model = "0xC9C4698B309482AE", right = "0x562E4C2A72A20A2F", left = "0xECDA45FE2912BC38", make = "0x1C97BB4B57671734", drop = "0xB349B42239365CDF",
    put = "0x8322B5196D98C143", shown = "0x05DB53CE80F94EE6", into = "0xD72A98A81AAF321E", screen = "0x92C93F43E72CA7D7", modelOf = "0x6DEF2C9A2589560C",
    ped = "0x6471F11FF69D8A77", off = "0xF863094301664992", press = "0x045C4FA1175DA798", on = "0xA29B3EAACAEDDFDA",
    pressed = "0x6A8DA5B50C5DE432",
} -- vise-validate: ignore
local function call(name: string, sig: string, ...: any): any
    local ok, r = pcall(vise.native.call, NATIVE[name], sig, ...)
    return if ok then r else nil
end
local function alive(h: any): boolean return h ~= nil and vise.native.handle_valid(h) == true end

local surface, phone, before, drawn = -1, nil :: any, -1, 0
local told = false

local function phoneInHand(): any
    local me = call("ped", "->h")
    if not alive(me) then return nil end
    local model = call("model", "h->u32", me)
    for _, hand in ipairs({ "right", "left" }) do
        local e = call(hand, "h->h", me)
        if alive(e) and type(model) == "number" and model ~= 0 and call("modelOf", "h->u32", e) == model then return e end
    end
    return nil
end
local function giveBack()
    if alive(phone) and before >= 0 then call("put", "h,i32,i32->i32", phone, 0, before) end
    if surface >= 0 then call("drop", "i32->", surface) end
    surface, phone, before, drawn = -1, nil, -1, 0
end
-- Draws a frame of the app. False when there is no phone to draw on.
local function show(paint: () -> ()): boolean
    local e = phoneInHand()
    if e == nil then return false end
    if phone ~= nil and phone ~= e then giveBack() end
    if surface < 0 then
        local id = call("make", "i32,i32,i32,b->i32", W, H, 28, false)
        if type(id) ~= "number" or id < 0 then return false end
        surface, drawn = id, 0
    end
    call("into", "i32->", surface)
    local ok, why = pcall(paint)
    call("into", "i32->", call("screen", "->i32") or 0)
    if not ok then
        if not told then told = true say("drawing failed: " .. tostring(why)) end
        return false
    end
    drawn += 1
    if phone == nil and drawn >= 3 then  -- an empty picture would flash
        local was = call("shown", "h,i32->i32", e, 0)
        before = if type(was) == "number" and was ~= surface then was else -1
        call("put", "h,i32,i32->i32", e, 0, surface)
        phone = e
        say("on the phone's display")
    end
    return true
end

-- ---- the look: measured on the game's own delivery app, in the kit's units (the display is 1080 high and 618 wide) ----
-- The display shows colours much brighter than the screen does: these are linear light.
-- The colours of the loading screen's picture (2026-12-22, the user): deep navy, a pink and purple sunset, teal water, sunny yellow.
local BLACK, CARD, EDGE, WHITE, GREY = { 12, 8, 34 }, { 28, 22, 68 }, { 255, 64, 160 }, { 245, 240, 250 }, { 150, 140, 185 }
local PINK, INK = { 255, 64, 160 }, { 12, 8, 34 }
local YELLOW, TEAL, DUSK = { 255, 208, 80 }, { 60, 220, 225 }, { 150, 40, 140 }
local LEFT, WIDE = 27, 564
local TALL, STEP, SHOWN = 129, 154, 5

local function words(t: string, x: number, y: number, cap: number, face: string, c: any, align: string?, room: number?)
    local size = Draw.cap_size(cap, face)
    if room then
        local w = Draw.measure(t, size, face)
        if w > room then size *= room / w end
    end
    Draw.text(t, x, y, { size = size, face = face, color = c, align = align, capline = true })
end
local function box(x: number, y: number, w: number, h: number, on: boolean)
    if on then
        Draw.round_rect(x - 6, y - 6, w + 12, h + 12, 17, EDGE)
        Draw.round_rect(x - 3, y - 3, w + 6, h + 6, 14, BLACK)
    end
    Draw.round_rect(x, y, w, h, 11, CARD)
end

local BLIPS, SPEEDBOAT, PIN = "0x6D1CC0F2D54799BB", "blip_boat_hire", "blip_ambient_dock" -- vise-validate: ignore; the game's own map icons
local function sign(name: string, x: number, y: number, side: number, c: any)
    local ok, there = pcall((vise :: any).gameui.texture_set, BLIPS)
    if ok and there == true then Draw.image({ key = BLIPS, name = name }, x - side / 2, y - side / 2, side, side, c) end
end

-- The boat's own picture, 352 x 208, as high as h; false when there is none.
local function photo(b: any, x: number, y: number, h: number): boolean
    if not have[tostring(b.id)] then return false end
    Draw.image({ key = BLIPS, name = "vicegarage_" .. string.lower(tostring(b.id)) }, x, y, h * 352 / 208, h, { 255, 255, 255 })
    return true
end

local function listPage()
    words(T("My Boats"), LEFT - 2, 64, 21, "bold", YELLOW)
    local boats = state.boats
    if #boats == 0 then
        words(T("You have no registered boats."), LEFT, 160, 17, "plain", GREY)
        return
    end
    if at < first then first = at elseif at > first + SHOWN - 1 then first = at - SHOWN + 1 end
    local y, place = 142, nil
    for i = first, math.min(#boats, first + SHOWN) do
        local b = boats[i]
        if b.place ~= place then
            words(tostring(b.place), LEFT - 2, y + 10, 21, "bold", TEAL, nil, WIDE)
            place = b.place
            y += 66
        end
        if y > 1080 then break end
        box(LEFT, y, WIDE, TALL, i == at)
        local text = 122
        if photo(b, LEFT + 10, y + 6, TALL - 12) then text = 224 else sign(SPEEDBOAT, LEFT + 62, y + TALL / 2, 84, PINK) end
        words(tostring(b.name), LEFT + text, y + TALL / 2 - 10, 20, "bold", WHITE, nil, WIDE - text - 28)
        y += STEP
    end
end

local function boatPage()
    local b = state.boats[at]
    Draw.rect(0, 0, 618, 118, CARD)
    Draw.rect(0, 116, 618, 3, PINK)
    words("<", LEFT, 58, 20, "plain", WHITE)
    words(tostring(b.name), 309, 58, 20, "bold", YELLOW, "center", 420)
    local why = tostring(b.why or "")
    local d = if photo(b, 309 - 220, 138, 260) then 268 else 0 -- how far the lines go down for the picture
    box(LEFT, 146 + d, WIDE, 176, row == 1)
    words(T("Request"), LEFT + 24, 180 + d, 20, "bold", if why == "" then WHITE else GREY)
    Draw.round_rect(LEFT + WIDE - 150, 164 + d, 128, 52, 26, BLACK)
    words(tostring(state.price), LEFT + WIDE - 86, 181 + d, 18, "bold", YELLOW, "center")
    words(if why ~= "" then why elseif b.road then T("Brought by truck, on its trailer.") else T("Delivered to the water near you."), LEFT + 24, 264 + d, 17, "plain", if why == "" then WHITE else GREY, nil, WIDE - 48)
    box(LEFT, 346 + d, WIDE, 86, row == 2)
    words(T("Set Destination"), LEFT + 24, 379 + d, 20, "bold", if b.marina then WHITE else GREY)
    Draw.shape("circle", LEFT + WIDE - 70, 366 + d, 46, 46, TEAL)
    sign(PIN, LEFT + WIDE - 47, 389 + d, 34, INK)
end

-- The loading screen: the mod's picture (the girls bringing a boat, with the app's name and line in it) and the bar; without the picture
-- a neon sunset on the water with the logo glowing over it and the name. About 90 pieces and 40 letters a frame.
local SPLASH = 1.6           -- seconds it shows at least
local SKY, GLOW, SUN, SUNLOW = { 3, 1, 8 }, { 60, 3, 34 }, { 255, 120, 18 }, { 235, 22, 98 }
local SEA, WAVE = { 1, 3, 10 }, { 255, 60, 120 }
local HORIZON = 700
local function splash()
    local t = since
    Draw.set_alpha(math.min(1, t / 0.35))
    if backdrop then
        Draw.image({ key = backdrop, name = MOREPICTURE }, 0, 0, 618, 1080, { 255, 255, 255 })
    else
        -- the sky, brighter towards the sea
        Draw.rect(0, 0, 618, HORIZON, SKY)
        Draw.shape("fade_down", 0, HORIZON - 420, 618, 420, GLOW, 180)
        Draw.shape("soft", 309 - 300, HORIZON - 300, 600, 460, { 200, 30, 60, 0.35 })
        -- the sun, half set, in stripes that drift down
        local sx, sy, sd = 309, HORIZON - 70, 340
        Draw.shape("soft", sx - sd, sy - sd, sd * 2, sd * 2, { 255, 90, 30, 0.35 })
        Draw.shape("circle", sx - sd / 2, sy - sd / 2, sd, sd, SUN)
        Draw.shape("fade_down", sx - sd / 2, sy, sd, sd / 2, { SUNLOW[1], SUNLOW[2], SUNLOW[3], 0.9 }, 180)
        local drift = (t * 18) % 22
        for i = 0, 6 do
            local y = sy - 30 + i * 22 + drift
            local h = 3 + i * 1.6
            if y < HORIZON then Draw.rect(sx - sd / 2, y, sd, math.min(h, HORIZON - y), { 20, 2, 16 }) end
        end
        -- the sea, the sun's light on it and the waves going by
        Draw.rect(0, HORIZON, 618, 1080 - HORIZON, SEA)
        Draw.shape("soft", sx - 190, HORIZON - 30, 380, 360, { 160, 30, 40, 0.5 })
        for i = 1, 16 do
            local k = i / 16
            local y = HORIZON + 6 + (k ^ 1.7) * 360
            local w = 40 + k * 230
            local x = sx + math.sin(t * (0.9 + k) + i * 1.7) * (30 + k * 120) - w / 2
            Draw.rect(x, y, w, 2 + k * 3, { WAVE[1], WAVE[2], WAVE[3], 0.55 * (1 - k * 0.5) })
            local x2 = (i * 97 + t * (20 + k * 60)) % 760 - 70
            Draw.rect(x2, y + 4, 30 + k * 60, 1 + k * 2, { 120, 40, 160, 0.35 })
        end
        Draw.rect(0, HORIZON - 1, 618, 2, { 255, 120, 160, 0.8 })
    end
    -- the picture has its own name and line; without it: the logo, glowing and breathing, the name and the line over the water
    if not backdrop then
        -- the logo, glowing and breathing
        local beat = 1 + math.sin(t * 3.2) * 0.04
        local d, ly = 170 * beat, 190
        Draw.shape("soft", 309 - d, ly - d, d * 2, d * 2, { 235, 22, 98, 0.6 })
        Draw.shape("circle", 309 - d / 2, ly - d / 2, d, d, PINK)
        if picture then Draw.image({ key = picture, name = PICTURE }, 309 - d / 2, ly - d / 2, d, d, { 255, 255, 255 }) end
        local ring = 170 + ((t * 70) % 90)
        Draw.shape("ring", 309 - ring / 2, ly - ring / 2, ring, ring, { 255, 90, 160, math.max(0, 0.8 - ((t * 70) % 90) / 90) })
        -- the name and the line under it, over the water
        words("Boat Hoes", 312, 814, 46, "bold", { 120, 4, 50 }, "center")
        words("Boat Hoes", 309, 810, 46, "bold", WHITE, "center")
        words(T("Your boat. Our girls. No questions asked."), 309, 876, 17, "plain", { 255, 150, 190 }, "center")
    end
    -- the bar: it fills while it shows, then a light runs along it until the boats are there
    local bw, bx, by = 300, 159, backdrop and 1040 or 960  -- under the boat in the picture
    if backdrop then Draw.shape("soft", bx - 40, by - 24, bw + 80, 56, { 10, 4, 20, 0.7 }) end
    Draw.round_rect(bx, by, bw, 8, 4, { 30, 6, 26 })
    local fill = math.min(1, t / SPLASH)
    Draw.round_rect(bx, by, math.max(8, bw * fill), 8, 4, PINK)
    local run = bx + ((t * 260) % (bw + 80)) - 40
    Draw.shape("soft", run - 40, by - 16, 80, 40, { 255, 200, 230, 0.7 })
    Draw.set_alpha(1)
end

local function paint()
    Draw.rect(0, 0, 618, 1080, BLACK)
    if not (since < SPLASH or not state) then  -- the pages: a sunset glow at the top, as in the picture
        Draw.shape("fade_down", 0, 0, 618, 360, DUSK, 0)
        Draw.shape("soft", 309 - 360, -260, 720, 420, { 255, 90, 150, 0.35 })
    end
    if since < SPLASH or not state then splash() elseif page and state.boats[at] then boatPage() else listPage() end
end

-- ---- the buttons ----
-- The phone's home screen is still there underneath and hears the game's menu controls: they are off while the app is open.
local PHONE_KEYS = {
    0x911CB09E, 0x0DC15ADD, 0x6319DB71, 0x4403F97F, 0xB1DA5574, 0x05CA7C52, 0xAD7FCC5B, 0x1AF81D9E, 0xA65EBAB4, 0x65F9EC5B, 0x82A9B758, 0xDEB34313,
    0x37933367, 0xC7B5340A, 0x22A3B800, 0x156F7119, 0x43DBF61F, 0x308588E6, 0xFBD7B3E6, 0xA4DB0458, 0x6DB8C62F, 0xD596CFB0, 0x771D6E13, 0x7C0162C0,
}
-- Not every press reaches the kit through VISE: a PlayStation pad without SDL, and the keys of a mod that has them rebound (JF PC Native
-- Controls), reach the game alone. The game says "not pressed" of a control that is off. So each is on for the moment it is asked about,
-- here and not by the kit, which keeps its first answer of a frame, and off again before the phone could hear it. Until a first button
-- was heard the phone keeps its own Back: there is always a way out.
local BACK_KEYS = { [0x308588E6] = true, [0x22A3B800] = true, [0x156F7119] = true }
local READ = {
    up = { 0x911CB09E, 0x0DC15ADD, 0x6319DB71 }, down = { 0x4403F97F, 0xB1DA5574, 0x05CA7C52 },
    accept = { 0x43DBF61F, 0x37933367, 0xC7B5340A }, back = { 0x308588E6, 0x22A3B800, 0x156F7119 },
}
local heard = false
local down: { [string]: boolean } = {}
local answers: { [string]: () -> boolean } = {}
for a in pairs(READ) do answers[a] = function(): boolean return down[a] == true end end
local function listen(dt: number)
    for a, list in pairs(READ) do
        down[a] = false
        for _, h in ipairs(list) do
            call("on", "i32,u32,b->", 0, h, true)
            if call("pressed", "i32,u32->b", 0, h) == true then down[a] = true end
        end
    end
    if Input.use_game_controls then Input.use_game_controls(answers) end  -- each time: the kit puts its own in when it starts
    Input.poll(dt)
    for a in pairs(READ) do
        if Input.held(a) then heard = true end
    end
    for _, h in ipairs(PHONE_KEYS) do
        if heard or not BACK_KEYS[h] then call("off", "i32,u32,b->", 0, h, false) end
    end
end
local function close()
    if not open then return end
    open, page, hold = false, false, 0.35
    giveBack()
    send("gone")
end
local function buttons()
    if since < SPLASH or not state then
        if Input.pressed("back") then close() end
        return
    end
    local n = #state.boats
    at = math.clamp(at, 1, math.max(1, n))
    if page then
        if Input.pressed("up") then row = 1 elseif Input.pressed("down") then row = 2 end
        if Input.pressed("back") then page = false
        elseif Input.pressed("accept") and state.boats[at] then
            local b = state.boats[at]
            if row == 1 and tostring(b.why or "") == "" then
                send("order", tostring(b.id))
                page = false
            elseif row == 2 and b.marina then
                send("route", tostring(b.id))
            end
        end
        return
    end
    if Input.pressed("up") then at = math.max(1, at - 1) elseif Input.pressed("down") then at = math.min(math.max(1, n), at + 1) end
    if Input.pressed("back") then close()
    elseif Input.pressed("accept") and n > 0 then page, row = true, 1 end
end

ev.on("vicegarage.boathoes.state", function(p: any)
    if type(p) == "table" and (tonumber(p.v) or 0) == V and type(p.boats) == "table" then
        state = p
        Letters.need(p)
        local n = tostring(p.ordered or "")
        if ordered ~= nil and n ~= ordered and open then close() putAway = 2 end
        ordered = n
    end
end)

ev.on("vicegarage.boathoes.words", function(p: any)
    if type(p) ~= "table" or type(p.words) ~= "table" then return end
    ours = p.words
    Letters.need(ours)
end)

ev.on("vicegarage.pictures.have", function(p: any)
    if type(p) ~= "table" or type(p.ids) ~= "string" then return end
    have, answered = {}, true
    for id in string.gmatch(p.ids, "%x+") do have[id] = true end
end)

vise.on_tick(function(dt: number)
    local g = (vise :: any).gameui
    if type(g) ~= "table" or not g.available() then return end
    Letters.tick(dt, open)
    if not app then
        wait -= dt
        if wait > 0 then return end
        -- No tile without the plugin: after a crash this script stays in the folder, also when the player then takes the mod out.
        if not state then wait = 1 send("open") return end
        wait = 5
        if not picture then
            local k = g.picture_load(ART)
            if type(k) ~= "string" then return end
            picture = k
        end
        if not backdrop and MORE then
            local k = g.picture_load(MORE)
            if type(k) == "string" then backdrop = k end
        end
        local id = g.phone.app_add("vicegarage_boathoes", "Boat Hoes", picture)
        if type(id) == "number" then app = id say("on the phone") send("picture", picture) end
        return
    end
    local pressed = g.phone.app_poll(app) == app
    if pressed and not open and hold <= 0 then
        open, page, at, first, since, state, asked = true, false, 1, 1, 0.0, nil, 0.0
        have, askedPics, answered = {}, 0.0, true
        listen(dt)
        Input.settle()  -- the press that opened the app
        heard = false
        say("opened")
    end
    if not open then
        if hold > 0 then
            listen(dt)
            if not Input.held("back") and not Input.held("accept") then hold -= dt end
        elseif putAway > 0 then
            putAway -= 1
            if g.phone.is_open() then call("press", "i32,u32,f32->b", 0, 0x308588E6, 1.0) end
        end
        return
    end
    since += dt
    asked -= dt
    if asked <= 0 then asked = 0.5 send("open") end  -- the price and the refusal follow what happens around the player
    askedPics -= dt
    if state and askedPics <= 0 then askedPics = 2 askPictures() end  -- a picture may be made meanwhile, or the mod be taken away
    listen(dt)
    buttons()
    if not open then return end
    if not g.phone.is_open() then return close() end
    Draw.begin_frame(dt)
    Draw.set_screen(W, H)
    if not show(paint) and since > 3 then
        say("no phone to draw on")
        close()
    end
    Draw.end_frame()
end)
vise.on_unload(function(_why: string)
    close()
    if app then (vise :: any).gameui.phone.app_remove(app) end
end)
