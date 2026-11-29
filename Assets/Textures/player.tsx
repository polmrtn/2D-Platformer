<?xml version="1.0" encoding="UTF-8"?>
<tileset version="1.10" tiledversion="1.12.2" name="Player" tilewidth="16" tileheight="16" tilecount="32" columns="4">
 <image source="player_sprites.png" width="64" height="128"/>
 <tile id="0">
  <properties>
   <property name="name" value="idle"/>
  </properties>
  <animation>
   <frame tileid="0" duration="300"/>
   <frame tileid="1" duration="150"/>
   <frame tileid="2" duration="200"/>
  </animation>
 </tile>
 <tile id="4">
  <properties>
   <property name="name" value="move"/>
  </properties>
  <animation>
   <frame tileid="4" duration="200"/>
   <frame tileid="5" duration="200"/>
   <frame tileid="6" duration="200"/>
   <frame tileid="7" duration="200"/>
  </animation>
 </tile>
 <tile id="8">
  <properties>
   <property name="name" value="jump"/>
  </properties>
  <animation>
   <frame tileid="8" duration="150"/>
  </animation>
 </tile>
 <tile id="12">
  <properties>
   <property name="name" value="shoot"/>
  </properties>
  <animation>
   <frame tileid="12" duration="150"/>
   <frame tileid="13" duration="150"/>
  </animation>
 </tile>
 <tile id="16">
  <animation>
   <frame tileid="16" duration="150"/>
   <frame tileid="17" duration="150"/>
  </animation>
 </tile>
 <tile id="20">
  <properties>
   <property name="name" value="dash"/>
  </properties>
  <animation>
   <frame tileid="20" duration="80"/>
   <frame tileid="21" duration="80"/>
  </animation>
 </tile>
 <tile id="24">
  <properties>
   <property name="name" value="downDash"/>
  </properties>
  <animation>
   <frame tileid="24" duration="100"/>
  </animation>
 </tile>
 <tile id="25">
  <properties>
   <property name="name" value="downDashLand"/>
  </properties>
  <animation>
   <frame tileid="25" duration="100"/>
  </animation>
 </tile>
 <tile id="28">
  <properties>
   <property name="name" value="death"/>
  </properties>
  <animation>
   <frame tileid="28" duration="400"/>
   <frame tileid="29" duration="800"/>
  </animation>
 </tile>
</tileset>
