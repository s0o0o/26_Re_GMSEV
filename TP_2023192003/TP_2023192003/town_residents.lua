-- C++ owns scheduling, random input, direction and movement validation.
function should_walk(resident_type, roll)
    if resident_type == 100 then return roll < 3 end -- Boss
    if resident_type == 101 then return roll < 2 end -- Pashmina
    return false
end
