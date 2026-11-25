<?xml version="1.0" encoding="UTF-8"?>
<tileset version="1.10" tiledversion="1.12.2" name="bat" tilewidth="16" tileheight="16" tilecount="8" columns="4">
 <image source="bat.png" width="64" height="32"/>
 <tile id="0">
  <properties>
   <property name="name" value="fly"/>
  </properties>
  <animation>
   <frame tileid="0" duration="100"/>
   <frame tileid="1" duration="100"/>
   <frame tileid="2" duration="100"/>
  </animation>
 </tile>
 <tile id="4">
  <properties>
   <property name="name" value="death"/>
  </properties>
  <animation>
   <frame tileid="4" duration="150"/>
   <frame tileid="5" duration="300"/>
   <frame tileid="6" duration="200"/>
   <frame tileid="7" duration="150"/>
  </animation>
 </tile>
</tileset>
