#!/bin/bash
routeNumPre="189"
encyptNumPre="137"
for((i=1;i<10000;i++))
do
  Number=$(printf "%09d\n" $i)
  #echo $Number
  routeNumber="${routeNumPre}${Number}"
  encyptNumber="${encyptNumPre}${Number}"
  #echo "encrypto number:${encyptNumber},routeNumber:${routeNumber}"
  #encyptStr=$(/data/aes_code/aes_code ${encyptNumber} |grep base64)
  encyptStr=$(/data/aes_code/aes_code ${encyptNumber} |grep urlencode)
  #echo $encyptStr
  result="${encyptStr#*:}" #取冒号后面的字符串
  #echo $result
  echo "${routeNumber};${result}" >> callee.csv
done

