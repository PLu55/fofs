function y = betaenv(t,alpha)
y=(1-cos(pi *t))/2 .*exp(t.*-alpha);
