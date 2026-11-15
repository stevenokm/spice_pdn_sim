FROM rockylinux:8.9-minimal

# Set this to the RPM's path relative to the Docker build context.
ARG XYCE_RPM=Install_Xyce_Release7.10.0_Intel64_RHEL8_Serial-gcc_norad.rpm
COPY ${XYCE_RPM} /tmp/xyce.rpm

# The published RPM identifies itself as XyceNF and installs under XyceNF_7.10.
RUN set -eu; \
    test "$(rpm -qp --qf '%{VERSION} %{ARCH}' /tmp/xyce.rpm)" = '7.10.0 x86_64'; \
    microdnf install -y blas lapack libgomp; \
    rpm -ivh /tmp/xyce.rpm; \
    microdnf clean all; \
    rm -f /tmp/xyce.rpm

ENV PATH="/usr/local/XyceNF_7.10/bin:${PATH}"
WORKDIR /work
ENTRYPOINT ["Xyce"]
CMD ["-h"]
