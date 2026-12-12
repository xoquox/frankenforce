mission("FELDSTELLUNGEN", "Alle bewaffneten Gegner im Einsatzgebiet ausschalten.", "SEKTOR 01 / FELDSTELLUNGEN", "data/sector-01.dcm.gz")
start(map_spawn_x-700,map_spawn_z+300)
waypoint(map_spawn_x-650,map_spawn_z+150)
waypoint(map_spawn_x-570,map_spawn_z-20)
goal(map_spawn_x-470,map_spawn_z-170,6,"A: ALLE GEGNER ELIMINIEREN")
object(3,map_spawn_x-695,map_spawn_z+305,0,0)
enemy(map_spawn_x+(-470.000000),map_spawn_z+(-140.000000),1.57079633,1,0,0)
enemy(map_spawn_x+(-447.709715),map_spawn_z+(-194.333993),1.57079633,0,0,7)
enemy(map_spawn_x+(-505.861926),map_spawn_z+(-166.850037),1.57079633,0,0,14)
enemy(map_spawn_x+(-439.046953),map_spawn_z+(-146.274299),1.57079633,0,0,5)
enemy(map_spawn_x+(-477.321725),map_spawn_z+(-211.356890),1.57079633,0,0,12)
enemy(map_spawn_x+(-494.145781),map_spawn_z+(-132.026572),1.57079633,1,0,3)
enemy(map_spawn_x+(-423.648427),map_spawn_z+(-182.471233),1.57079633,0,0,10)
enemy(map_spawn_x+(-515.265919),map_spawn_z+(-193.494608),1.57079633,0,0,1)
enemy(map_spawn_x+(-451.460994),map_spawn_z+(-119.282101),1.57079633,0,0,8)
enemy(map_spawn_x+(-448.268722),map_spawn_z+(-222.694891),1.57079633,0,0,15)
enemy(map_spawn_x+(-524.334702),map_spawn_z+(-144.549260),1.57079633,1,0,6)
enemy(map_spawn_x+(-409.880039),map_spawn_z+(-151.169432),1.57079633,0,0,13)
enemy(map_spawn_x+(-503.118094),map_spawn_z+(-227.089332),1.57079633,0,0,4)
enemy(map_spawn_x+(-484.783425),map_spawn_z+(-102.602297),1.57079633,0,0,11)
enemy(map_spawn_x+(-411.120830),map_spawn_z+(-211.439634),1.57079633,0,0,2)
object(5,map_spawn_x+(-450),map_spawn_z+(-160),0,0)
object(5,map_spawn_x+(-505),map_spawn_z+(-190),0,0)
object(5,map_spawn_x+(-475),map_spawn_z+(-230),0,0)

-- LOGIC
function on_tick()
  for i=1,goal_count do
    if not done(i) then update_goal(i) end
  end
end
