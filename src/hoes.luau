-- The Boat Hoes tile on the game's phone (hoes.h). It opens the page of the game's own delivery app; the plugin sees to it that the page
-- lists the player's boats then, and brings the one that is ordered. ViceGarageBoats writes this file into VISE's scripts folder and takes
-- it away again.
local V = 1
local ev = vise.events
local DELIVERY = "ScooterBros"  -- the game's own app, as VISE names it

local app: number? = nil
local picture: string? = nil
local wait = 0.0
local waiting = false  -- for the plugin's word that the list is the boats'
local seen, quiet = false, 0.0  -- the page has been there; seconds without it
local open = false

local function say(s: string) vise.log("Boat Hoes: " .. s) end
local function send(what: string) ev.emit("vicegarage.boathoes.do", { v = V, what = what }) end

local function target(phone: any): any
    for _, list in ipairs({ "home_apps", "unlocked_apps" }) do
        local ok, all = pcall(phone[list])
        if ok and type(all) == "table" then
            for _, a in ipairs(all) do
                say(string.format("%s: %s tile %s label %s slot %s custom %s", list, tostring(a.id), tostring(a.tile_id), tostring(a.label_hash), tostring(a.slot), tostring(a.display_name)))
            end
            for _, a in ipairs(all) do
                if not a.custom and type(a.display_name) == "string" and string.find(string.lower(a.display_name), "scooter", 1, true) then return a.id end
            end
        end
    end
    return DELIVERY
end

ev.on("vicegarage.boathoes.state", function(p: any)
    if type(p) ~= "table" or (tonumber(p.v) or 0) ~= V or p.boats ~= true or not waiting then return end
    waiting = false
    local phone = (vise :: any).gameui.phone
    local ok, why = phone.open_app(target(phone))
    if ok == true then
        open, seen, quiet = true, false, 0.0
    else
        say("the page did not open: " .. tostring(why))
        send("gone")
    end
end)

local last = ""
vise.on_tick(function(dt: number)
    local g = (vise :: any).gameui
    if type(g) ~= "table" or not g.available() then return end
    if not app then
        wait -= dt
        if wait > 0 then return end
        wait = 5
        if not picture then
            local k = g.picture_load(ART)
            if type(k) ~= "string" then return end
            picture = k
        end
        local id = g.phone.app_add("vicegarage_boathoes", "Boat Hoes", picture)
        if type(id) == "number" then app = id say("on the phone") end
        return
    end
    if g.phone.app_poll(app) == app and not waiting then
        waiting = true
        send("open")
    end
    local s = g.phone.screen_state()
    if type(s) == "table" then
        local now = string.format("open %s home %s fill %s busy %s focus %s %s", tostring(g.phone.is_open()), tostring(s.home_active), tostring(s.home_fill_active), tostring(s.native_overlay_busy), tostring(s.focused_app_id), tostring(s.focused_app_kind))
        if now ~= last then last = now say(now) end
        if open then
            if not s.home_active then seen = true end
            if s.home_active and seen or not g.phone.is_open() then quiet += dt else quiet = 0 end
            if quiet > 0.5 then open = false send("gone") end
        end
    end
end)
vise.on_unload(function(_why: string)
    if app then (vise :: any).gameui.phone.app_remove(app) end
    if open or waiting then send("gone") end
end)
