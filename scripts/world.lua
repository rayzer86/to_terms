-- scripts/world.lua
-- Här skriver du och Magnus värld, brott och händelser utan att röra C-koden.

local M = {}

M.meta = {
    titel = "Skuggor i Terminalen",
    plats = "Bakgatan"
}

M.brott = {
    {
        id = "cykel",
        namn = "Plocka en olåst cykel",
        nerve_cost = 2,
        cash_min = 40,
        cash_max = 120,
        lyckad_text = "Du rullade iväg med en hyfsad cykel innan någon hann blinka."
    },
    {
        id = "kiosk",
        namn = "Länsa nattkiosken",
        nerve_cost = 6,
        cash_min = 250,
        cash_max = 650,
        lyckad_text = "Kontanter och en påse chips med hem utan att lämna spår."
    }
}

function M.utfor_brott(index, spelar_nerve)
    local b = M.brott[index]
    if not b then
        return false, 0, 0, "Ogiltigt val."
    end

    if spelar_nerve < b.nerve_cost then
        return false, 0, 0, "Du har för lite nerve kvar för det där."
    end

    local vinst = math.random(b.cash_min, b.cash_max)
    return true, b.nerve_cost, vinst, b.lyckad_text
end

return M