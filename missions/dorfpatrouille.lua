mission("DORFPATROUILLE", "Drei Kontrollpunkte im Ort erreichen und bestaetigen.", "SEKTOR 01 / ORTSKERN", "data/sector-01.dcm.gz")
start(map_spawn_x, map_spawn_z)
goal(map_spawn_x + -85, map_spawn_z + 55, 0, "A: E HALTEN - SICHERN")
goal(map_spawn_x + 125, map_spawn_z + 100, 0, "B: E HALTEN - SICHERN")
goal(map_spawn_x + 80, map_spawn_z + -160, 0, "C: E HALTEN - SICHERN")
enemy(map_spawn_x + -67.0000000, map_spawn_z + 55.0000000, 3.14159265, 0, 0, 0)
enemy(map_spawn_x + -98.2730869, map_spawn_z + 67.1583372, 3.14159265, 0, 0, 7)
enemy(map_spawn_x + -83.4250183, map_spawn_z + 37.0690370, 3.14159265, 0, 0, 14)
enemy(map_spawn_x + 135.9503237, map_spawn_z + 114.2860215, 3.14159265, 0, 0, 5)
enemy(map_spawn_x + 107.2756186, map_spawn_z + 96.8621179, 3.14159265, 0, 0, 12)
enemy(map_spawn_x + 140.1893713, map_spawn_z + 90.3416875, 3.14159265, 0, 0, 3)
enemy(map_spawn_x + 75.3232876, map_spawn_z + -142.6181600, 3.14159265, 0, 0, 10)
enemy(map_spawn_x + 71.7077854, map_spawn_z + -175.9762066, 3.14159265, 0, 0, 1)
enemy(map_spawn_x + 96.9059662, map_spawn_z + -153.8203313, 3.14159265, 0, 0, 8)

-- LOGIC
function on_tick()
  for i=1,3 do
    if not done(i) then update_goal(i) end
  end
end
