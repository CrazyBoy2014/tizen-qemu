#!/bin/sh -x
BRIDGE=bridge1
TAP=$1
BASE=en0

#get network information
IP=`ipconfig getifaddr $BASE`
NETMASK=`ifconfig $BASE | grep "inet " | awk '{print $4}'`
GW=`netstat -rn | grep ^default | awk '{print $2}'`

sysctl -w net.inet.ip.forwarding=1
sysctl -w net.link.ether.inet.proxyall=1
sysctl -w net.inet.ip.fw.enable=1

#create bridge and add interfaces
CHECK_BR=`ifconfig | grep ^bridge1:`
if [ "$CHECK_BR" = "" ]
then
    ifconfig $BRIDGE create
fi
ifconfig $BRIDGE addm $BASE
ifconfig $BRIDGE addm $TAP
ifconfig $BRIDGE up
ifconfig $BASE delete $IP
ifconfig $BRIDGE $IP netmask $NETMASK

#change network interface of default gateway
NET=`netstat -rn | grep ^default | awk '{print $6}'`
if [ $NET != $BRIDGE ];then
route change default $GW
fi
