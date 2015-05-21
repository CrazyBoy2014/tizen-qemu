#!/bin/sh -x
BRIDGE=bridge1
TAP=$1
BASE=en0
echo "TAP: $1"
echo "get base network information"
IP=`ipconfig getifaddr $BASE`
NETMASK=`ifconfig $BASE | grep "inet " | awk '{print $4}'`
GW=`netstat -rn | grep ^default | awk '{print $2}'`
echo "IP: $IP"
echo "NETMASK: $NETMASK"
echo "GW: $GW"

echo "create bridge interface"
CHECK_BR=`ifconfig | grep ^bridge1:`
echo "CHECK_BR: $CHECK_BR"
if [ "$CHECK_BR" = "" ]
then
    ifconfig $BRIDGE create
fi

echo "add base network and tap device to bridge"
ifconfig $BRIDGE addm $BASE
ifconfig $BRIDGE addm $TAP
ifconfig $BRIDGE up

echo "set IP of base network to bridge"
ifconfig $BASE delete $IP
ifconfig $BRIDGE $IP netmask $NETMASK

echo "change network interface of default gateway"
NET=`netstat -rn | grep ^default | awk '{print $6}'`
if [ $NET != $BRIDGE ];then
    echo "route change default $GW"
    route change default $GW
fi
