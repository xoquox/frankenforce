mission("DORFPATROUILLE", "Drei Geiseln befreien und zum Sammelpunkt am Spielerstart begleiten.", "SEKTOR 01 / ORTSKERN", "data/sector-01.dcm.gz")
start(map_spawn_x-400, map_spawn_z+500)
waypoint(map_spawn_x-300,map_spawn_z+350)
waypoint(map_spawn_x-180,map_spawn_z+200)
goal(map_spawn_x-400, map_spawn_z+500, 4, "A: GEISELN ZUM SAMMELPUNKT BEGLEITEN", 0, 14)
object(7, map_spawn_x+(-85), map_spawn_z+(55), 0, 0)
object(7, map_spawn_x+(125), map_spawn_z+(100), 0, 0)
object(7, map_spawn_x+(80), map_spawn_z+(-160), 0, 0)
object(3, map_spawn_x-392, map_spawn_z+508, 0, 0)
enemy(map_spawn_x+(-67.000000),map_spawn_z+(55.000000),3.14159265,0,0,0)
enemy(map_spawn_x+(-98.273087),map_spawn_z+(67.158337),3.14159265,0,0,7)
enemy(map_spawn_x+(-83.425018),map_spawn_z+(37.069037),3.14159265,0,0,14)
enemy(map_spawn_x+(135.950324),map_spawn_z+(114.286022),3.14159265,0,0,5)
enemy(map_spawn_x+(107.275619),map_spawn_z+(96.862118),3.14159265,0,0,12)
enemy(map_spawn_x+(140.189371),map_spawn_z+(90.341687),3.14159265,0,0,3)
enemy(map_spawn_x+(75.323288),map_spawn_z+(-142.618160),3.14159265,0,0,10)
enemy(map_spawn_x+(71.707785),map_spawn_z+(-175.976207),3.14159265,0,0,1)
enemy(map_spawn_x+(96.905966),map_spawn_z+(-153.820331),3.14159265,0,0,8)

-- LOGIC
function on_tick()
  for i=1,goal_count do
    if not done(i) then update_goal(i) end
  end
end
