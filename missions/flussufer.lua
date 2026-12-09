mission("FLUSSUFER", "Vom suedlichen Dorf die Vorposten umgehen oder bekaempfen. Die Seilfaehre sichern und ans andere Ufer uebersetzen.", "SUEDDORF / VORPOSTEN / NORDUFER", "data/sector-01.dcm.gz")
start(map_spawn_x-680, map_spawn_z + 1720)
ferry_lock(2)
waypoint(1370, 3450)
waypoint(1150, 3210)
goal(965, 2960, 1, "A: VORPOSTEN PASSIEREN")
goal(ferry_1, ferry_2, 2, "B: WACHEN BESIEGEN / E SICHERN")
goal(ferry_3, ferry_4, 3, "C: MIT FAEHRE UEBERSETZEN")
enemy(1363, 3445, 3.14159265, 0, 0, 0)
enemy(1377, 3455, 3.14159265, 0, 0, 7)
enemy(1143, 3205, 3.14159265, 0, 0, 14)
enemy(1157, 3215, 3.14159265, 0, 0, 5)
enemy(958, 2955, 3.14159265, 0, 0, 12)
enemy(972, 2965, 3.14159265, 0, 0, 3)
local vx, vz = ferry_3-ferry_1, ferry_4-ferry_2
local length = (vx*vx+vz*vz)^0.5
if length > 0 then
  vx=vx/length
  vz=vz/length
  enemy(ferry_1 + vx*(-15) - vz*(-13), ferry_2 + vz*(-15) + vx*(-13), 3.14159265, 0, 0, 10)
  enemy(ferry_1 + vx*(-15) - vz*(0), ferry_2 + vz*(-15) + vx*(0), 3.14159265, 0, 0, 1)
  enemy(ferry_1 + vx*(-15) - vz*(13), ferry_2 + vz*(-15) + vx*(13), 3.14159265, 0, 0, 8)
  enemy(ferry_1 + vx*(-27) - vz*(-13), ferry_2 + vz*(-27) + vx*(-13), 3.14159265, 0, 0, 15)
  enemy(ferry_1 + vx*(-27) - vz*(0), ferry_2 + vz*(-27) + vx*(0), 3.14159265, 0, 0, 6)
  enemy(ferry_1 + vx*(-27) - vz*(13), ferry_2 + vz*(-27) + vx*(13), 3.14159265, 0, 0, 13)
  enemy(ferry_3 + vx*(15) - vz*(-13), ferry_4 + vz*(15) + vx*(-13), 3.14159265, 0, 0, 4)
  enemy(ferry_3 + vx*(15) - vz*(0), ferry_4 + vz*(15) + vx*(0), 3.14159265, 0, 0, 11)
  enemy(ferry_3 + vx*(15) - vz*(13), ferry_4 + vz*(15) + vx*(13), 3.14159265, 0, 0, 2)
end

-- LOGIC
function on_tick()
  if near(1,32) then complete(1) end
  if done(1) and alive(7,12)==0 then secure(2) end
  if done(2) and arrived() then complete(3) end
end
