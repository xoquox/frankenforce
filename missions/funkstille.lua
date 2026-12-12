mission("FUNKSTILLE", "Drei Funkstellen sichern und das Netz wiederherstellen.", "SEKTOR 01 / ORTSRAND", "data/sector-01.dcm.gz")
start(map_spawn_x+500, map_spawn_z+400)
waypoint(map_spawn_x+400,map_spawn_z+250)
waypoint(map_spawn_x+250,map_spawn_z+100)
goal(map_spawn_x + 0, map_spawn_z + -95, 0, "A: E HALTEN - SICHERN")
goal(map_spawn_x + 220, map_spawn_z + -245, 0, "B: E HALTEN - SICHERN")
goal(map_spawn_x + -190, map_spawn_z + -390, 0, "C: E HALTEN - SICHERN")
enemy(map_spawn_x + 18.0000000, map_spawn_z + -95.0000000, 3.14159265, 0, 0, 0)
enemy(map_spawn_x + -13.2730869, map_spawn_z + -82.8416628, 3.14159265, 0, 0, 7)
enemy(map_spawn_x + 1.5749817, map_spawn_z + -112.9309630, 3.14159265, 0, 0, 14)
enemy(map_spawn_x + 230.9503237, map_spawn_z + -230.7139785, 3.14159265, 0, 0, 5)
enemy(map_spawn_x + 202.2756186, map_spawn_z + -248.1378821, 3.14159265, 0, 0, 12)
enemy(map_spawn_x + 235.1893713, map_spawn_z + -254.6583125, 3.14159265, 0, 0, 3)
enemy(map_spawn_x + -194.6767124, map_spawn_z + -372.6181600, 3.14159265, 0, 0, 10)
enemy(map_spawn_x + -198.2922146, map_spawn_z + -405.9762066, 3.14159265, 0, 0, 1)
enemy(map_spawn_x + -173.0940338, map_spawn_z + -383.8203313, 3.14159265, 0, 0, 8)

-- LOGIC
function on_tick()
  for i=1,goal_count do
    if not done(i) then update_goal(i) end
  end
end
