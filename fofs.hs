{-# LANGUAGE ForeignFunctionInterface, EmptyDataDecls #-}
{-# INCLUDE "fofs.h" #-}

module Fofs where

import Foreign.C
import Foreign.Ptr
import Foreign.ForeignPtr

data FofBank

foreign import ccall 
  fof_newBank :: CInt -> CInt -> IO (Ptr FofBank)
--extern FofBank* fof_newBank(int samplingRate, int channels);

foreign import ccall 
  fof_freeBank :: Ptr FofBank -> IO ()
--extern void fof_freeBank(FofBank* bank);

foreign import ccall 
  fof_add_M_Fof :: Ptr FofBank -> CDouble -> CFloat -> CFloat -> CFloat ->
     CFloat -> CFloat -> CFloat -> CFloat -> CFloat -> IO ()

--extern void fof_add_M_Fof(FofBank* bank,
--	double time, float ampl, float freq, float gliss, float phi,
--	float beta, float bw, float amin, float cutoff );


foreign import ccall 
  fof_add_S_Fof :: Ptr FofBank -> CDouble -> CFloat -> CFloat -> CFloat ->
     CFloat -> CFloat -> CFloat -> CFloat -> CFloat ->  CFloat -> IO ()


--extern void fof_add_S_Fof(FofBank* bank,
--	double time, float ampl, float freq, float gliss, float phi,
--	float beta, float bw, float amin, float cutoff, float pan );

foreign import ccall 
  fof_add_Q_Fof :: Ptr FofBank -> CDouble -> CFloat -> CFloat -> CFloat ->
     CFloat -> CFloat -> CFloat -> CFloat -> CFloat ->  CFloat -> CFloat -> 
     IO ()

--extern void fof_add_Q_Fof(FofBank* bank,
--	double time, float ampl, float freq, float gliss, float phi,
--	float beta, float bw, float amin, float cutoff, float pan1, float pan2 );


foreign import ccall 
  fof_computeOneBuffer :: Ptr FofBank -> CInt -> CInt -> Ptr CFloat -> IO ()
--extern int fof_computeOneBuffer(FofBank* bank, int iBeg, int nsamp, ExternSamples *buf);
	

--extern void fof_cleanup(void);
--

foreign import ccall
  fof_cleanup :: IO ()
                 
                 
{-
run = do

-}
{-

run = do
  fb <- fof_newBank
  fof_add_M_Fof fb t a f g phi b bw amin co
  let bytes = nsamp * 4
  buf <- mallocForeignPtrArray bytes
  fof_computeOneBuffer fb ib nsamp buf
  
-}

-- if time is represented as double (52+1 bit mant.) it take more that 3200 years
-- before accuracy will be less than 1/fs

tT = 1.0/44100.0 -- Time between samples
nsamp = 256 -- Frame size (number of samples in each time frame)

run = do
  fb <- fof_newBank 44100 1
  buf <- mallocForeignPtrArray $ fromIntegral (nsamp * 4)
  loop 0 fb buf
    where 
      loop ib fb buf = do
        let i = ib + nsamp
        let t = (fromIntegral i) * tT
            -- do computations up to t
        fof_computeOneBuffer fb ib nsamp buf
            -- write to file here !
        loop (ib + nsamp) fb buf


withFofs :: (Ptr FofBank -> IO ()) -> IO ()
withFofs fn = do
  fb <- fof_newBank 44100 1
  fn fb