-- scripts/prylar.lua
local P = {}

P.katalog = {
    laptop_edsbyn = {
        namn = "Stulen företags-laptop",
        kategori = "stoldgods",
        basvarde = 850,
        min_faktor = 0.15,   -- Går aldrig under 15 % av basvärdet
        skala = 0.02,        -- Hur snabbt överskott pressar priset
        stackbar = true,
        stolen = true
    },
    kofot = {
        namn = "Tung kofot",
        kategori = "verktyg",
        basvarde = 120,
        min_faktor = 0.50,
        skala = 0.005,
        stackbar = false,
        stolen = false
    }
}

function P.berakna_pris(pryl_id, antal_i_omlopp)
    local p = P.katalog[pryl_id]
    if not p then return 0 end

    local n = math.max(0, tonumber(antal_i_omlopp) or 0)
    local skala = p.skala or 0.01
    local min_f = p.min_faktor or 0.10

    -- Hyperbolisk dämpning: ökar n kraftigt sjunker priset mjukt mot min_f * basvarde
    local faktor = 1.0 / (1.0 + (n * skala))
    if faktor < min_f then
        faktor = min_f
    end

    return math.max(1, math.floor((p.basvarde * faktor) + 0.5))
end

return P