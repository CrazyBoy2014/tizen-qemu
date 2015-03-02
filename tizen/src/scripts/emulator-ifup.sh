#!/bin/sh -x
BRIDGE=bridge1
TAP=$1
BASE=en0

#get base network information
IP=`ipconfig getifaddr $BASE`
NETMASK=`ifconfig $BASE | grep "inet " | awk '{print $4}'`
GW=`netstat -rn | grep ^default | awk '{print $2}'`

#create bridge interface
CHECK_BR=`ifconfig | grep ^bridge1:`
if [ "$CHECK_BR" = "" ]
then
    ifconfig $BRIDGE create
fi

#add base network and tap device to bridge
ifconfig $BRIDGE addm $BASE
ifconfig $BRIDGE addm $TAP
ifconfig $BRIDGE up

#set IP of base network to bridge
ifconfig $BASE delete $IP
ifconfig $BRIDGE $IP netmask $NETMASK

#change network interface of default gateway
NET=`netstat -rn | grep ^default | awk '{print $6}'`
if [ $NET != $BRIDGE ];then
route change default $GW
fi
