#!/bin/sh +x

NETMASK=`ifconfig $BASE | grep "inet " | awk '{print $4}' | cut -d : -f2`
GW=`netstat -rn | grep ^0.0.0.0 | awk '{print $2}'`
BR=bridge1

# Check if bridge interface exists.
CHECK_BR=`ifconfig $BR`
if [ "$CHECK_BR" = "" ]
then
    BASEIPADDR=`ip addr show eth0 | awk '/inet / {print $2}' | cut -d/ -f1`
    brctl addbr $BR
else
    BASEIPADDR=`ip addr show $BR | awk '/inet / {print $2}' | cut -d/ -f1`
fi

# ifconfig up tap device.
ifconfig $1 0.0.0.0 promisc up

if [ "$2" != "" ]
then
    # Take interface down.
    ifdown $2
    ifconfig $2 0.0.0.0 promisc up

    # Add tap device and interface to bridge.
    brctl addif $BR $2
fi
brctl addif $BR $1

# Add the default route.
ifconfig $BR $BASEIPADDR netmask $NETMASK

NET=`netstat -rn | grep ^0.0.0.0 | awk '{print $8}'`
if [ "$NET" != "$BR" ]
then
    route add default gw $GW
fi
exit 0
