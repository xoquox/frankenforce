mission("HOEHENLINIE", "Die Wachen ausschalten und den dreistoeckigen Wachturm auf der obersten Plattform erobern.", "SEKTOR 01 / NORDHOEHEN", "data/sector-01.dcm.gz")
start(map_spawn_x-600, map_spawn_z)
waypoint(map_spawn_x-500,map_spawn_z-160)
waypoint(map_spawn_x-380,map_spawn_z-340)
goal(map_spawn_x-160, map_spawn_z-538, 5, "A: OBERE TURMPLATTFORM SICHERN", 1, 12)
object(0, map_spawn_x-160, map_spawn_z-538, 0, 0)
object(5, map_spawn_x-180, map_spawn_z-513, 0, 0)
object(6, map_spawn_x-153, map_spawn_z-528, 1.57079633, 0)
object(3, map_spawn_x-594, map_spawn_z+5, 0, 0)
enemy(map_spawn_x+(-160.0),map_spawn_z+(-515.0),3.14159265,0,0,0)
enemy(map_spawn_x+(-144.464347),map_spawn_z+(-554.960055),3.14159265,0,0,7)
enemy(map_spawn_x+(-182.911786),map_spawn_z+(-535.987523),3.14159265,0,0,14)
enemy(map_spawn_x+(-141.745639),map_spawn_z+(-524.00792),3.14159265,0,0,5)
enemy(map_spawn_x+(-164.009516),map_spawn_z+(-560.647821),3.14159265,0,0,12)
enemy(map_spawn_x+(-172.341177),map_spawn_z+(-518.591359),3.14159265,0,0,3)
enemy(map_spawn_x+(-137.789871),map_spawn_z+(-543.975799),3.14159265,0,0,10)
enemy(map_spawn_x+(-180.414042),map_spawn_z+(-548.5956080000001),3.14159265,0,0,1)
enemy(map_spawn_x-160,map_spawn_z-538,3.14159265,1,1,8,9)

-- LOGIC
function on_tick()
  for i=1,goal_count do
    if not done(i) then update_goal(i) end
  end
end
