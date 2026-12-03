-- scripts/world.lua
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
        risk = 20,
        cash_min = 40,
        cash_max = 120,
        lyckad_text = "Du rullade iväg med en hyfsad cykel innan någon hann blinka.",
        bonus_text = "Snyggt läge – du hittade en extra sedelklämma i sadelväskan!",
        strul_text = "Du fick med cykeln, men kedjan skramlade värre än ett skrotlass.",
        miss_text = "En granne hostade till på balkongen och du drog därifrån tomhänt."
    },
    {
        id = "kiosk",
        namn = "Länsa nattkiosken",
        nerve_cost = 6,
        risk = 45,
        cash_min = 250,
        cash_max = 650,
        lyckad_text = "Kontanter och en påse chips med hem utan att lämna spår.",
        bonus_text = "Kassan var nyss uppräknad – rena jackpotten!",
        strul_text = "Du kom undan med stålarna, men välte en displayställning på vägen ut.",
        miss_text = "Larmet tjöt och du fick kasta dig in i gränden utan en spänn."
    },
    {
        id = "kontor_stold",
        namn = "Rensa bakdörren på ett lokalkontor",
        nerve_cost = 10,
        risk = 65,
        cash_min = 700,
        cash_max = 1600,
        lyckad_text = "Ett par bärbara och en kvarglömd plånbok följde med i väskan.",
        bonus_text = "Ren utdelning – ingen kamera fångade ens siluetten.",
        strul_text = "Du hann ut med grejerna, men kände ett obehagligt varsel i nacken.",
        miss_text = "Nattvakten kom runt hörnet tidigare än väntat. Bara att backa."
    }
}

function M.utfor_brott(index, spelar_nerve, spelar_luck, spelar_omen)
    local b = M.brott[index]
    if not b then
        return false, 0, 0, 0, "Ogiltigt val."
    end

    if spelar_nerve < b.nerve_cost then
        return false, 0, 0, 0, "Du har för lite nerve kvar för det där."
    end

    local luck = tonumber(spelar_luck) or 0
    local omen = tonumber(spelar_omen) or 0

    local effektiv_risk = (b.risk or 30) - (luck * 2) + (omen * 2)
    if effektiv_risk < 5 then effektiv_risk = 5 end
    if effektiv_risk > 95 then effektiv_risk = 95 end

    local roll = math.random(1, 100)

    if roll > effektiv_risk then
        local vinst = math.random(b.cash_min, b.cash_max)
        local omen_delta = 0

        if roll <= math.max(5, math.floor(effektiv_risk * 0.25)) then
            vinst = math.floor(vinst * 1.35)
            return true, b.nerve_cost, vinst, 0, b.bonus_text
        end

        if roll >= effektiv_risk - 6 and omen < 5 then
            omen_delta = 1
            return true, b.nerve_cost, vinst, omen_delta, b.strul_text
        end

        return true, b.nerve_cost, vinst, 0, b.lyckad_text
    else
        local omen_delta = (roll >= 85) and 1 or 0
        return false, b.nerve_cost, 0, omen_delta, b.miss_text
    end
end

return M