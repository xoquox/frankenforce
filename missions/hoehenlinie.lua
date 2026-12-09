mission("HOEHENLINIE", "Drei Beobachtungsposten in den noerdlichen Huegeln sichern.", "SEKTOR 01 / NORDHOEHEN", "data/sector-01.dcm.gz")
start(map_spawn_x, map_spawn_z - 320)
goal(map_spawn_x + -90, map_spawn_z - 320 + -100, 0, "A: E HALTEN - SICHERN")
goal(map_spawn_x + 160, map_spawn_z - 320 + -235, 0, "B: E HALTEN - SICHERN")
goal(map_spawn_x + -220, map_spawn_z - 320 + -420, 0, "C: E HALTEN - SICHERN")
enemy(map_spawn_x + -72.0000000, map_spawn_z - 320 + -100.0000000, 3.14159265, 0, 0, 0)
enemy(map_spawn_x + -103.2730869, map_spawn_z - 320 + -87.8416628, 3.14159265, 0, 0, 7)
enemy(map_spawn_x + -88.4250183, map_spawn_z - 320 + -117.9309630, 3.14159265, 0, 0, 14)
enemy(map_spawn_x + 170.9503237, map_spawn_z - 320 + -220.7139785, 3.14159265, 0, 0, 5)
enemy(map_spawn_x + 142.2756186, map_spawn_z - 320 + -238.1378821, 3.14159265, 0, 0, 12)
enemy(map_spawn_x + 175.1893713, map_spawn_z - 320 + -244.6583125, 3.14159265, 0, 0, 3)
enemy(map_spawn_x + -224.6767124, map_spawn_z - 320 + -402.6181600, 3.14159265, 0, 0, 10)
enemy(map_spawn_x + -228.2922146, map_spawn_z - 320 + -435.9762066, 3.14159265, 0, 0, 1)
enemy(map_spawn_x + -203.0940338, map_spawn_z - 320 + -413.8203313, 3.14159265, 0, 0, 8)

-- LOGIC
function on_tick()
  for i=1,3 do
    if not done(i) then update_goal(i) end
  end
end
