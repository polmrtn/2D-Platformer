<?xml version="1.0" encoding="UTF-8"?>
<tileset version="1.10" tiledversion="1.12.2" name="skeleton" tilewidth="16" tileheight="16" tilecount="6" columns="3">
 <image source="skeleton.png" width="48" height="32"/>
 <tile id="0">
  <properties>
   <property name="name" value="walk"/>
  </properties>
  <animation>
   <frame tileid="0" duration="200"/>
   <frame tileid="1" duration="200"/>
  </animation>
 </tile>
 <tile id="3">
  <properties>
   <property name="name" value="death"/>
  </properties>
  <animation>
   <frame tileid="3" duration="300"/>
   <frame tileid="4" duration="300"/>
  </animation>
 </tile>
</tileset>
