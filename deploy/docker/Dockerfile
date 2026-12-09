FROM    127.0.0.1:5000/homed-service:latest
ARG     TARGETARCH
RUN     mkdir /etc/homed
RUN     ln -s /data/homed-custom-gree.conf /etc/homed/homed-custom-gree.conf
RUN     ln -s /data/homed.log /var/log/homed.log
COPY    homed-custom-gree-$TARGETARCH /usr/bin/homed-custom-gree
CMD     ["/usr/bin/homed-custom-gree"]
