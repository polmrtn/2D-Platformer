<?xml version="1.0" encoding="UTF-8"?>
<tileset version="1.10" tiledversion="1.12.2" name="checkpoint" tilewidth="16" tileheight="16" tilecount="6" columns="3">
 <image source="checkpoint.png" width="48" height="32"/>
 <tile id="0">
  <properties>
   <property name="name" value="off"/>
  </properties>
  <animation>
   <frame tileid="0" duration="150"/>
  </animation>
 </tile>
 <tile id="3">
  <properties>
   <property name="name" value="on"/>
  </properties>
  <animation>
   <frame tileid="3" duration="150"/>
   <frame tileid="4" duration="120"/>
   <frame tileid="5" duration="120"/>
  </animation>
 </tile>
</tileset>
